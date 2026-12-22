# Windows Weixin SQLCipher Key Analysis Tutorial

> 更新（2026-12-21）：本机微信已升级到 4.2.0.53，4.1.10.53 的 codec-context mask 方案在 4.2 失效。
> 当前正式实现改为扫描 XOR 混淆的 `com.Tencent.WCDB.Config.Cipher` blob，详见文末第 18 节。
> 第 1–17 节保留为 4.1.10.53 的分析记录。

本文记录一次从零分析 Windows 微信新版数据库密钥的过程。目标很明确：

> 找到能通过数据库 page HMAC 验证的 32 字节 SQLCipher `enc_key`。

这不是只找一个疑似 key 的字节串，而是必须用真实 `.db` 的第一页验证通过。验证通过后，这个 key 才能被 `ksana` 的 SQLCipher 解密器使用。

本文基于本机环境：

- Weixin: `D:\Weixin\4.1.10.53`
- Main module: `Weixin.dll`
- Data root: `C:\Users\<user>\Documents\xwechat_files`
- Example account: `wxid_...`
- Project: `D:\MilesLi\ksana`

地址、偏移和 mask 可能随微信版本变化。方法比具体地址更重要。

## 0. 核心机制概览

旧版方案依赖内存中较直接的 key/salt 形式，常见扫描目标是：

```text
x'<64 hex key><32 hex salt>'
```

新版 Windows 微信中，目标数据库的真实 SQLCipher `enc_key` 不再以这种形式稳定出现。有效路径变为：

1. 在运行中的微信主进程内定位 SQLCipher codec context。
2. 从 codec context 追踪 holder 和 key buffer。
3. key buffer 中的数据可能是 raw key，也可能是 masked key。
4. 对 masked key 使用固定 32 字节 mask 做 XOR 还原。
5. 使用目标数据库第一页 HMAC 验证候选 key。
6. 只有 HMAC 验证通过，才认为找到了真实 `enc_key`。

关键关系：

```text
masked_key = real_key XOR fixed_mask
real_key   = masked_key XOR fixed_mask
```

## 1. 用到的工具

先说一个总原则：

```text
静态扫描回答“代码在哪里、字符串在哪里、结构大概长什么样”。
动态 hook 回答“运行时谁调用了它、寄存器里是什么、对象里真实值是什么”。
HMAC 验证回答“这个 key 到底是不是真的”。
```

不要把三件事混在一起。静态扫描不能证明 key 正确，hook 也不能单独证明 key 正确。最终判断必须回到数据库验证。

### 项目内工具

这些工具都在 `examples/src` 下：

- `analyze_weixin_sqlcipher.cpp`
  静态分析 `Weixin.dll`，找 SQLCipher 字符串、RVA、xref。

- `probe_weixin_sqlcipher.cpp`
  动态探针，给 Weixin 进程设置硬件断点，观察 SQLCipher page codec/context 边界。

- `find_weixin_masked_keys.cpp`
  诊断工具，扫描 codec context，读取 masked key buffer，XOR mask 后验证 key。

- `verify_dbs.cpp`
  端到端验证工具，扫描 key、解密数据库、输出 SQLite。

正式接入点：

- `src/core/key_finder.cpp`
  已把新版 codec-context key scan 接入 `find_keys_for_databases()`。

### 外部工具

- `rg`
  快速搜索源码和二进制字符串。

- `llvm-objdump.exe`
  反汇编 `Weixin.dll` 指定地址范围。

- CMake / MSBuild
  编译 `ksana`、example 和 UI。

- Windows API
  读取进程内存：
  - `CreateToolhelp32Snapshot`
  - `Module32FirstW`
  - `VirtualQueryEx`
  - `ReadProcessMemory`
  - `OpenProcess`

  动态探针使用：
  - `DebugActiveProcess`
  - `WaitForDebugEvent`
  - `GetThreadContext`
  - `SetThreadContext`
  - CPU debug registers `Dr0` - `Dr3`

## 2. 旧方法是什么

旧方法主要依赖 WeFlow 文章里的 Windows hook 定位逻辑：

1. 定位 `Weixin.dll`。
2. 读取 `.rdata` 和 `.text`。
3. 在 `.rdata` 里找字符串：

   ```text
   com.Tencent.WCDB.Config.Cipher
   ```

4. 在 `.text` 找引用这个字符串的指令，例如：

   ```asm
   lea rdx, [rip+rel32]
   ```

5. 根据前后 `lea rcx`、`lea rdx` 和 `CC CC CC CC` 函数边界找到 wrapper hook 点。
6. 在 hook 附近或内存里扫这种旧格式：

   ```text
   x'<64 hex key><32 hex salt>'
   ```

旧版里，key 和 salt 会比较直接地出现在内存中。我们拿到候选后，用数据库第一页 HMAC 验证。

## 2.1 为什么要找 `Weixin.dll`

Windows 微信不是只有一个进程、一个 exe。你会看到：

```text
Weixin.exe
WeChatAppEx.exe
多个 helper / plugin process
```

如果只盯 `Weixin.exe` 文件本身，很容易看错地方。真正大量业务代码、WCDB/SQLCipher 相关代码在主进程加载的 `Weixin.dll` 里。

判断依据：

1. 旧版 WeFlow Windows 方案的锚点 `com.Tencent.WCDB.Config.Cipher` 在 `Weixin.dll`。
2. 新版 SQLCipher 字符串 `PRAGMA cipher_*`、`PBKDF2_HMAC_SHA512`、`SQLite format 3` 也在 `Weixin.dll`。
3. 主 `Weixin.exe` 进程运行时加载 `Weixin.dll`，而其他小进程可能没有加载它。

所以第一步不是“随便扫所有进程”，而是：

```text
找到真正加载 Weixin.dll 的 Weixin.exe 进程
-> 读取它的 Weixin.dll 模块 base
-> RVA + base 得到运行时地址
```

例如：

```text
Weixin.dll base = 0x7ff822960000
RVA 0x32bd240
VA  = 0x7ff822960000 + 0x32bd240
    = 0x7ff825c1d240
```

如果找错进程，会出现两个典型现象：

- `Weixin.dll not found in target process`
- hook 地址设置了但永远不命中

本次实际验证中，多个 `Weixin.exe` 进程存在，但只有主进程加载了 `Weixin.dll`。

## 2.2 什么时候用静态扫描，什么时候用 hook

### 先用静态扫描

静态扫描适合回答这些问题：

- `Weixin.dll` 里有没有我们关心的字符串？
- SQLCipher 相关代码大概在哪个区域？
- 哪些函数引用了 `PBKDF2_HMAC_SHA512`、`SQLite format 3`？
- 是否存在固定常量，例如 32 字节 XOR mask？
- 可以推测哪些结构字段，例如 `context + 16`、`context + 104`？

静态扫描的好处：

- 不需要微信刚好执行到某段代码。
- 不会受数据库缓存影响。
- 可以反复分析同一个 DLL。
- 适合找锚点、找范围、找 pattern。

静态扫描的限制：

- 看不到运行时对象的真实地址。
- 看不到哪个 DB 当前加载了 context。
- 看不到寄存器和栈上的实时参数。
- 不能证明某个 32 字节数据就是 key。

所以静态扫描通常用于定位代码线索、字符串锚点和结构访问模式，不用于直接提取真实 key。

### 再用 hook / 动态探针

hook 或硬件断点适合回答这些问题：

- 这个函数运行时是否真的被调用？
- 调用时 `rcx/rdx/r8/r9` 是什么？
- `rsi` 指向的 context 长什么样？
- page codec 前后是否出现明文 page？
- key material 是否只在调用瞬间被还原？

hook 的好处：

- 能看到真实运行时状态。
- 能确认静态推测是否正确。
- 能观察 context、holder、key pointer 的实际地址。

hook 的限制：

- 如果微信没有触发对应数据库访问，断点不会命中。
- 如果数据库 page 已缓存，也可能不走 page codec。
- 需要调试权限，可能影响目标进程。
- 硬件断点只有 4 个，必须精挑位置。

所以 hook 通常用于验证静态推断在运行时是否成立，例如确认函数是否被调用、寄存器是否指向预期对象。

### 最后用 HMAC 验证

不管静态扫描还是 hook，最终都必须用：

```text
validate_key(db_path, candidate_key)
```

也就是：

```text
候选 key -> 计算 page 1 HMAC -> 和数据库尾部 HMAC 对比
```

验证通过才是真的 key。

### 本次实际选择顺序

本次分析的顺序是：

```text
旧 hook 复查
-> 发现 wrapper 不给 key
-> 静态扫描 SQLCipher 字符串
-> 反汇编找到 config / codec / crypto 区域
-> 动态探针尝试 page codec
-> page codec 不稳定命中
-> 回到静态反汇编 crypto context
-> 发现 fixed mask 和 context 结构
-> 内存结构扫描
-> HMAC 验证 key
```

这不是绕路，而是每一步都在回答一个不同问题。

## 3. 旧方法为什么失效

新版 `Weixin.dll` 里，`com.Tencent.WCDB.Config.Cipher` 仍然能找到，但它只带我们到 WCDB 配置包装层。

实际观察：

- 能断到旧 wrapper。
- 寄存器里看到的是 page/config/wrapper 对象。
- 栈和浅层对象里没有可验证的 32 字节 key。
- 用旧正则扫描出的候选不能通过目标 DB 的 HMAC。

结论：

```text
Config.Cipher 还可作为入口定位参考，
但不再是拿 key 的最终位置。
```

旧方法定位到的是 WCDB 配置包装层。新版中，这一层仍然存在，但不再稳定暴露可验证的 SQLCipher `enc_key`。

## 3.1 我们如何排除旧方向

旧方向不是拍脑袋放弃的，而是逐步排除。

### 排除 1：旧 wrapper 仍能找到，但拿不到 key

`com.Tencent.WCDB.Config.Cipher` 仍然存在。按旧逻辑可以找到 wrapper 附近的 hook 点。

但动态观察后发现：

```text
rcx / rdx / r8 / r9 指向配置对象、page wrapper 或 buffer 信息
不是 32 字节 SQLCipher enc_key
```

继续扫寄存器、栈、浅层对象，也没有能通过 HMAC 的候选。

结论：

```text
旧入口还在，但 key 已经不在那里。
```

### 排除 2：旧的 `x'key+salt'` 内存格式失效

旧扫描逻辑是找：

```text
x'<64 hex key><32 hex salt>'
```

新版中确实还能在某些进程里扫到类似字符串，但 salt 和目标 DB 对不上，或者 key 验证不过。

结论：

```text
字符串格式匹配，不代表候选 key 有效。
必须 HMAC 验证。
```

### 排除 3：salt 附近不是 key

后来发现目标 DB 的 salt 会出现在主 `Weixin.exe` 内存里。例如 `message_0.db` 的 salt 能命中。

自然猜想是：

```text
key 会不会就在 salt 附近？
```

于是做了 `salt window` 扫描：

```text
salt 前后 4KB
每 1 字节尝试一个 32 字节候选
raw 和 masked 都验证
```

结果：

```text
message_0.db salt window candidates=8177
found=0
```

结论：

```text
salt 在内存里，但 key 不在 salt 附近。
```

这一步很重要，因为它阻止我们继续在 salt 附近浪费时间。

### 排除 4：page codec hook 不稳定

静态分析找到了 page codec 边界：

```text
0x5034de0
0x5034f1e
0x5034fcc
```

理论上可以 hook page codec 看明文页或上下文。

但实际运行中：

- 如果微信没有触发 DB 读写，断点不命中。
- 如果 page 已缓存，断点也不命中。
- 点聊天未必触发目标数据库 page codec。

结论：

```text
page codec hook 可用于验证，但不是最稳定的 key 提取入口。
```

最后我们转向更稳定的方式：

```text
直接扫描已经存在于内存里的 codec context 结构。
```

## 4. 新分析入口：SQLCipher 字符串

既然旧 wrapper 不给 key，就要找真正干解密活的 SQLCipher 代码。

先在 `Weixin.dll` 中搜索 SQLCipher 相关字符串：

```powershell
rg -a "PRAGMA cipher_|PRAGMA kdf_iter|HMAC_SHA512|PBKDF2_HMAC_SHA512|SQLite format 3" D:\Weixin\4.1.10.53\Weixin.dll
```

发现新版 `Weixin.dll` 里确实内置 SQLCipher 逻辑。关键字符串包括：

```text
PRAGMA cipher_
PRAGMA kdf_iter
PRAGMA cipher_page_size = %d;
PRAGMA cipher_use_hmac = %d;
PRAGMA cipher_hmac_algorithm = %s;
PRAGMA cipher_kdf_algorithm = %s;
HMAC_SHA512
PBKDF2_HMAC_SHA512
SQLite format 3
```

这说明我们应该追 SQLCipher codec，而不是继续追 WCDB wrapper。

## 4.1 为什么找这些字符串

这些字符串是静态分析锚点。

```text
com.Tencent.WCDB.Config.Cipher
```

这个字符串指向 WCDB 配置层。

```text
PRAGMA cipher_*
PRAGMA kdf_iter
HMAC_SHA512
PBKDF2_HMAC_SHA512
SQLite format 3
```

这些字符串指向 SQLCipher 自身的配置、KDF、HMAC 和 page codec 相关代码。

为什么这些字符串重要：

- `PRAGMA cipher_*`
  SQLCipher 配置项，说明这里有 cipher 参数处理。

- `PRAGMA kdf_iter`
  KDF 迭代次数配置，说明这里靠近 key derivation 设置。

- `HMAC_SHA512`
  SQLCipher 4 的 page HMAC 算法。

- `PBKDF2_HMAC_SHA512`
  SQLCipher 4 的 KDF 算法。

- `SQLite format 3`
  解密后的 SQLite page 1 header。

如果一个 DLL 同时包含这些字符串，就基本可以确定：

```text
SQLCipher 相关代码就在这个 DLL 里。
```

这也是为什么继续分析 `Weixin.dll`，而不是跳到别的随机模块。

## 5. 静态分析 `Weixin.dll`

编译静态分析工具：

```powershell
cmake -S . -B build_ui
cmake --build build_ui --config Debug --target analyze_weixin_sqlcipher
```

运行：

```powershell
.\build_ui\examples\Debug\analyze_weixin_sqlcipher.exe
```

它做三件事：

1. 解析 PE section。
2. 在 `.rdata` 找 SQLCipher 字符串。
3. 在 `.text` 找对这些字符串的 RIP-relative 引用。

### 静态 xref 的目的

字符串本身在 `.rdata`，只是数据。

真正有用的是：

```text
谁引用了这些字符串？
```

例如某条指令：

```asm
lea rdx, [rip+rel32]
```

如果它算出来的地址正好是 `PBKDF2_HMAC_SHA512` 字符串，那么这条指令所在函数就很可能在处理 KDF 算法。

所以流程是：

```text
字符串地址
-> 找 .text 里的引用
-> 得到代码位置
-> 反汇编周边函数
```

这就是静态扫描的价值：从“一个字符串”变成“一段代码”。

关键结果：

```text
HMAC_SHA512          rva=0x8cab1a4
PBKDF2_HMAC_SHA512  rva=0x8cab1f2
PRAGMA kdf_iter     rva=0x8cab266
SQLite format 3     rva=0x8cab440
```

重要 xref 区域：

```text
SQLCipher pragma/config: 0x5033200 ~ 0x50345xx
page codec boundary:     0x5034de0
crypto/context entry:    0x32bd240
```

注意：这些是 `Weixin.dll` 的 RVA，不是运行时 VA。运行时地址需要：

```text
VA = module_base + RVA
```

例如运行时 `Weixin.dll` base 是：

```text
0x7ff822960000
```

那么：

```text
0x32bd240 -> 0x7ff825c1d240
```

## 6. 反汇编确认关键区域

使用 `llvm-objdump.exe` 看 SQLCipher config 区域：

```powershell
llvm-objdump.exe -d --no-show-raw-insn `
  --start-address=0x185033200 `
  --stop-address=0x185034600 `
  D:\Weixin\4.1.10.53\Weixin.dll
```

这里能看到大量 PRAGMA 相关逻辑，例如：

```asm
lea rdx, [rip+...]  ; cipher_page_size
lea rdx, [rip+...]  ; cipher_hmac_algorithm
lea r8,  [rip+...]  ; PBKDF2_HMAC_SHA512
```

这块负责配置，不一定直接给 key。

再看 page codec 边界：

```powershell
llvm-objdump.exe -d --no-show-raw-insn `
  --start-address=0x185034de0 `
  --stop-address=0x185035120 `
  D:\Weixin\4.1.10.53\Weixin.dll
```

这里能看到 `SQLite format 3` 被写入 page 1 的路径。它说明这是 SQLCipher page 处理边界。

再看更底层的 crypto/context 入口：

```powershell
llvm-objdump.exe -d --no-show-raw-insn `
  --start-address=0x1832bd240 `
  --stop-address=0x1832bd900 `
  D:\Weixin\4.1.10.53\Weixin.dll
```

这里出现了真正关键的东西。

## 6.1 为什么反汇编要分三段看

不要一上来反汇编整个 `Weixin.dll`。它太大，信息会淹没你。

本次分三段：

### 第一段：pragma/config 区域

```text
0x5033200 ~ 0x50345xx
```

看这里是为了确认：

- SQLCipher 配置函数存在。
- page size / hmac / kdf 算法如何配置。
- `PBKDF2_HMAC_SHA512` 是否被引用。

这段主要对应 SQLCipher 配置处理。

### 第二段：page codec 区域

```text
0x5034de0
```

看这里是为了确认：

- 是否处理 page 1。
- 是否写入 `SQLite format 3`。
- 是否调用底层 crypto/page cipher 函数。

这段主要对应 SQLCipher page codec 处理。

### 第三段：crypto/context 区域

```text
0x32bd240
```

看这里是为了确认：

- key material 从 context 哪些字段来。
- 是否有 mask/XOR。
- provider/vtable 如何调用。
- context 结构如何扫描。

这段主要对应底层 crypto/context 访问。

最终拿 key 主要靠第三段。

## 7. 关键发现：固定 32 字节 mask

在 `0x32bd240` 附近看到一组固定 32 字节常量：

```text
55 e8 9c 9f cc 23 e3 28
3f 46 54 d4 f9 d7 23 7e
4a cc 82 e5 ca d1 41 2c
5f c6 59 cb 2a 33 ad af
```

代码会用这组常量对 context 中的 key material 做 XOR。

专业解释：

- 内存里保存的是 masked key。
- 使用时用固定 mask XOR 还原。
- 还原后就是 SQLCipher `enc_key`。

## 7.1 怎么判断这不是普通常量

看到 32 字节常量时，不能立刻说它就是 mask。

需要结合上下文判断：

1. 常量长度正好是 32 字节。
2. SQLCipher `enc_key` 也是 32 字节。
3. 反汇编中对 context buffer 做 XOR。
4. XOR 后的结果能通过数据库 HMAC。

前 3 条只能说明“可能是 mask”。

第 4 条才说明：

```text
这组常量确实可以还原真实 key。
```

换句话说：

```text
反汇编给假设，HMAC 给证明。
```

## 8. 推出 codec context 结构

从 `0x32bd240` 反汇编观察到一些稳定访问模式：

```asm
movslq 16(%rsi), %rax
movq   104(%rsi,%rax,8), %rdi
...
movq   8(%rdi), %rcx
movq   16(%rdi), %rcx
```

实际扫描时可简化为寻找这种结构：

```text
context + 16  == 32
context + 104 -> holder
context + 112 -> holder
holder + 8    -> key buffer candidate
holder + 16   -> key buffer candidate
```

对 key buffer 做两种尝试：

1. 直接当 raw key。
2. XOR fixed mask 后当 real key。

最后必须用数据库 page HMAC 验证。

## 8.1 为什么扫描 context，而不是 hook context

理论上可以 hook `0x32bd240`，在函数入口直接读 `rsi`。

但实际工程上，直接扫描 context 更稳：

- 不需要等微信再次访问 DB。
- 不依赖用户刚好点到某个会话。
- 不受 page cache 影响。
- 一次扫描可以拿到多个已加载 DB 的 key。

hook 更适合用来确认结构：

```text
断到 0x32bd240
-> 看 rsi
-> 确认 rsi+16 / rsi+104 / holder+8 的含义
```

确认之后，正式提 key 更适合扫描：

```text
在进程内存里扫描所有符合 context 约束的结构
-> 逐个验证 key
```

本次最终就是这么做的。

## 8.2 context 扫描为什么不会误报太多

因为它不是只找 32 字节数据，而是连续筛选：

```text
context + 16 == 32
context + 104/112 是合理用户态指针
holder + 8/16 是合理用户态指针
key buffer 能读到 32 字节
raw 或 masked 解码后能通过 HMAC
```

前面的结构条件减少候选数量，最后的 HMAC 消灭误报。

## 9. 为什么必须 HMAC 验证

在进程内存中，符合 32 字节长度的数据太多。只要扫描范围足够大，总会遇到大量疑似 key 的数据。

所以判断标准不能是：

```text
长度是 32 字节
位置看起来合理
字节看起来随机
```

唯一可靠标准是：

```text
用这个 key 对目标数据库 page 1 做 HMAC 校验，结果等于 page 尾部 HMAC。
```

项目里的验证逻辑在：

```text
src/core/database.cpp
src/core/key_validator.cpp
```

核心流程：

```text
salt      = page[0:16]
mac_salt  = salt XOR 0x3a
mac_key   = PBKDF2_HMAC_SHA512(enc_key, mac_salt, iter=2)
digest    = HMAC_SHA512(mac_key, page_payload + page_number)
compare digest with page_hmac
```

验证通过，key 才是真的。

## 10. 诊断工具：扫描 masked key

编译：

```powershell
cmake --build build_ui --config Debug --target find_weixin_masked_keys
```

只验证一个库：

```powershell
.\build_ui\examples\Debug\find_weixin_masked_keys.exe `
  --pid 14400 `
  --target-exact message_0.db `
  --scan-contexts `
  --max-candidates 200000
```

成功输出：

```text
FOUND codec-context/masked
context=0x253c0468180
holder=0x253bee60900
key_ptr=0x253c03dedf0
decoded_key=ea85f172aa45e31bcddc914bc491b8336d837fae1789a9c9cceaa917198c7cea
  matches message_0.db
```

这表示：

- 在 codec context 结构里找到 key buffer。
- key buffer 是 masked 状态。
- XOR mask 后得到 `decoded_key`。
- `decoded_key` 通过 `message_0.db` 的 HMAC 验证。

这不是猜出来的，是数学验证出来的。

## 11. 端到端验证

编译：

```powershell
cmake --build build_ui --config Debug --target verify_dbs
```

验证单库：

```powershell
.\build_ui\examples\Debug\verify_dbs.exe `
  --db-name message_0.db `
  --max-dbs 1 `
  --output-dir build_ui\verify_output
```

成功输出：

```text
process memory scan: scanning for 1 db file(s)
verified candidates: 1
decrypted message_0.db -> build_ui\verify_output\message_0.db.sqlite
decrypted count: 1
```

验证全库：

```powershell
.\build_ui\examples\Debug\verify_dbs.exe `
  --all `
  --output-dir build_ui\verify_output_all
```

本次结果：

```text
verified candidates: 19
decrypted count: 19
```

当前 20 个数据库中拿到 19 个 key。缺失的 `favorite_fts.db` 大概率是当前微信进程没有加载它的 codec context。触发微信访问收藏全文索引后，再扫描可能拿到。

## 12. 已拿到的示例 key

`message_0.db`：

```text
ea85f172aa45e31bcddc914bc491b8336d837fae1789a9c9cceaa917198c7cea
```

这个 key 已验证并成功解密。

## 12.1 本次 19/20 说明什么

全库扫描拿到 19 个 key，不是因为算法只能支持 19 个，而是因为当前进程内只发现 19 个已加载 codec context。

新版 key 表现为“一库一 context”：

```text
某个 DB 被微信打开
-> 对应 codec context 在内存里
-> 能扫到 key
```

如果某个库当前没被微信使用：

```text
没有 context
-> 扫不到 key
```

本次缺失的是：

```text
favorite_fts.db
```

推测原因：

```text
收藏全文索引库当前没有被微信加载。
```

这和方法是否有效是两回事。

## 13. 新旧方法对比

| 项目 | 旧版 | 新版 |
|---|---|---|
| 主要入口 | `com.Tencent.WCDB.Config.Cipher` | SQLCipher codec context |
| key 存放形式 | 明文或接近明文 | masked key |
| 搜索方式 | 字符串 + wrapper 附近扫描 | context 结构扫描 |
| 判断标准 | key+salt 格式 + HMAC | XOR mask 后 HMAC |
| 稳定性 | 对旧版本有效 | 对新版 4.1.10.53 有效 |

简要对比：

```text
旧版：扫描较直接的 key/salt 内存表示。
新版：扫描 codec context，读取 key buffer，必要时 XOR mask 后验证。
```

## 14. 正式接入位置

新版扫描已经并入：

```text
src/core/key_finder.cpp
```

正式流程：

```text
find_keys_for_databases(db_paths)
  -> 读取目标数据库 salt
  -> 旧版 x'key+salt' 扫描
  -> 新版 codec-context masked key 扫描
  -> validate_key(db, candidate)
  -> 返回 verified candidates
```

UI 解密按钮最终也走这个函数，所以 UI 不需要单独知道新版细节。

## 15. 手动复现路线

按这个顺序做，能手动复现同样结论：

1. 确认旧方法只能到 `Config.Cipher` wrapper，不能验证 key。
2. 在 `Weixin.dll` 搜 SQLCipher 字符串。
3. 用 PE/xref 找到 SQLCipher config 和 page codec 区域。
4. 反汇编 `0x32bd240` 附近。
5. 找到固定 32 字节 XOR mask。
6. 根据 context 访问模式推断：

   ```text
   context + 16 == 32
   context + 104 / 112 -> holder
   holder + 8 / 16 -> key buffer
   ```

7. 扫 Weixin 进程内存中的候选 context。
8. 读取 key buffer。
9. 尝试 raw key 和 `masked_key XOR mask`。
10. 用数据库 page 1 HMAC 验证。
11. 验证通过后，用解密器输出 SQLite。

## 15.1 分析决策树

下面是更接近实战的判断流程。

### 情况 A：找不到 `Weixin.dll`

先别分析 key。

应该检查：

- 是否选错进程。
- 当前进程是否只是 helper。
- `Weixin.dll` 是否加载在另一个 `Weixin.exe` pid 中。

处理：

```text
枚举所有 Weixin.exe
-> 找加载 Weixin.dll 的那个
-> 记录 module base
```

### 情况 B：能找到 `Config.Cipher`，但没有 key

这是新版常见情况。

处理：

```text
不要继续在 wrapper 附近硬扫
转向 SQLCipher 字符串
```

### 情况 C：能找到 SQLCipher 字符串

处理：

```text
做静态 xref
-> 找 PRAGMA / HMAC / PBKDF2 / SQLite format 3 的引用
-> 反汇编周边函数
```

### 情况 D：找到 page codec，但 hook 不命中

可能原因：

- DB 没有访问。
- page 已缓存。
- 断点位置不是当前路径。

处理：

```text
不要卡死在 hook
继续看 crypto/context 函数
```

### 情况 E：发现 mask 和 context 访问模式

处理：

```text
写 context scanner
-> raw key 验证
-> masked key 验证
-> HMAC 通过后确认
```

### 情况 F：某个库没有 key

处理：

```text
确认其他库是否能拿到
如果能，说明方法成立
缺失库可能未加载 context
触发微信访问对应功能后重扫
```

## 15.2 分析中每一步的“退出条件”

为了避免跑偏，每一步都要有退出条件。

### 旧 wrapper 分析

继续条件：

```text
能看到 key-like 数据，并且可能验证通过
```

退出条件：

```text
寄存器/栈/浅层对象都没有 verified key
```

### salt 附近扫描

继续条件：

```text
salt window 内出现 verified key
```

退出条件：

```text
窗口内所有候选 HMAC 都失败
```

本次 `message_0.db`：

```text
8177 candidates
0 found
```

所以退出。

### page codec hook

继续条件：

```text
稳定命中，并能看到 context/key/page
```

退出条件：

```text
触发微信操作仍不命中，或者只适合辅助确认
```

### codec context 扫描

继续条件：

```text
能找到 verified key
```

退出条件：

```text
没有任何 context 候选通过 HMAC
```

本次结果：

```text
context_candidates=1818
found=19
```

所以这是正确主线。

## 16. 常见问题

### 为什么不用直接扫全内存 32 字节？

因为误报太多。32 字节随机数据在进程里到处都是。必须先缩小到 SQLCipher codec context，再做 HMAC 验证。

### 为什么有的库没有 key？

新版 key 是按库存在 codec context 里的。如果微信当前没有打开某个库，它的 context 可能不在内存里。触发微信访问这个库后再扫，可能会出现。

### 为什么 `favorite_fts.db` 没拿到？

当前进程里没有发现它对应的 verified codec key。很可能是该 FTS 库没有被当前微信会话加载。

### 这个 mask 是不是永远不变？

不能保证。它来自当前版本 `Weixin.dll` 的反汇编。升级微信后应重新按本文流程确认：

```text
SQLCipher strings -> xref -> crypto/context -> mask -> HMAC verification
```

### 旧扫描还需要保留吗？

需要。旧版微信可能仍然适用旧的 `x'key+salt'` 格式。当前实现保留旧扫描，同时加入新版 codec-context 扫描。

## 16.1 关于静态扫描、hook、运行时扫描的关键问答

这个小节专门记录一个容易混淆的问题：

```text
是不是现在唯一拿 key 的方式只有 hook？
只通过静态扫描是不是不可能了？
我们的实现到底需不需要 hook？
```

答案是：

```text
纯静态扫描 DLL：不能直接拿真实 key。
hook：可以辅助分析，但不是最终实现必须项。
当前正式实现：不 hook，只读运行时内存里的 codec context。
```

最重要的区分是：

```text
静态扫描：定位 DLL 中的代码线索、字符串锚点、mask 常量和结构访问模式。
hook：验证运行时调用路径、寄存器和对象布局。
正式实现：读取运行时内存，扫描 codec context，并用 HMAC 验证 key。
```

### 为什么纯静态扫描不能直接拿 key

纯静态扫描看的对象是磁盘上的文件：

```text
D:\Weixin\4.1.10.53\Weixin.dll
```

这个文件里有代码、字符串、常量和结构访问方式，但没有某个用户当前登录账号的真实数据库 key。

静态扫描能告诉我们：

```text
SQLCipher 代码在哪里
mask 常量是什么
context 结构大概怎么访问
哪些函数值得重点看
```

但真实 key 是微信运行时为具体数据库准备的，存在于进程内存中。因此只看 DLL 文件本身，不可能直接得到真实 key。

因此，静态分析 DLL 只能得到提取方法和结构线索，不能直接得到用户当前数据库的真实 `enc_key`。

### hook 是不是唯一方式

不是。

hook 能观察运行时状态。例如：

```text
函数有没有被调用
寄存器里有什么
rsi 指向哪个 context
page codec 前后是什么状态
```

所以 hook 很适合用来验证静态推断。

但 hook 有几个问题：

- 需要微信刚好执行到那个函数。
- 如果目标 DB 没有被访问，断点不会命中。
- 如果 page 已经缓存，page codec 可能不再走。
- 调试附加本身更重，也更不稳定。

因此 hook 是一个很好的研究工具，但不是最稳的正式提取方式。

### 当前正式实现为什么不需要 hook

这次分析最后发现：

```text
真实 key 存在于 SQLCipher codec context 里。
key buffer 是 masked 状态。
只要能找到 context，就可以读取 key buffer。
```

所以正式实现直接做：

```text
读取 Weixin.exe 运行时内存
-> 扫描符合形状的 codec context
-> 读取 holder / key buffer
-> masked_key XOR fixed_mask
-> HMAC 验证
-> 得到真实 enc_key
```

这里没有：

```text
DebugActiveProcess
SetThreadContext
Dr0/Dr1/Dr2/Dr3 断点
修改目标进程执行流
```

它只是读取进程内存，然后验证 key。

### 三种方法的关系

可以把三者这样区分：

| 方法 | 看什么 | 解决什么问题 | 能不能单独拿最终 key |
|---|---|---|---|
| 静态扫描 | DLL 文件 | 找字符串、常量、函数、结构线索 | 不能 |
| hook | 运行时调用状态 | 验证寄存器、对象、调用路径 | 可以辅助，但不稳定 |
| 运行时结构扫描 | 进程内存 | 找 codec context 和 masked key buffer | 可以，当前正式实现 |

因此最终理解应该是：

```text
研究阶段：静态扫描 + 反汇编 + 少量 hook 辅助确认。
正式实现：不 hook，只读进程内存并验证 key。
```

## 16.2 当时的两次关键追问

这一节保留当时最容易误解的两个问题。它们很重要，因为如果这里想错了，后面就会把工程实现做偏：要么以为“必须 hook 才能拿 key”，要么以为“静态扫描 DLL 就应该直接吐出 key”。

### 问题 1：现在唯一拿 key 的方式是不是只有 hook 了，只通过静态扫描不可能了？

回答：

```text
不是只有 hook。
但只靠纯静态扫描 DLL，也确实拿不到真实 key。
```

这里要分清“静态扫描”和“运行时扫描”。

静态扫描看的东西是磁盘上的 `Weixin.dll`。它能告诉我们：

```text
SQLCipher 相关代码在哪里
哪些字符串能当锚点
固定 mask 是什么
codec context 大概怎么组织
```

但真实 key 属于当前登录账号、当前数据库、当前运行中的微信进程。它不会直接躺在磁盘 DLL 里。

hook 的价值是帮助确认运行时状态：

```text
这个函数运行时会不会被调用
寄存器里的 context 指针是谁
context + 16 / context + 104 / holder + 8 是否真的是我们推测的结构
```

但是 hook 不是唯一方式，也不是最终最稳定方式。确认结构以后，正式实现可以直接读进程内存，扫描已经存在的 codec context，再用 HMAC 验证候选 key。

最关键的理解是：

```text
静态扫描不能直接输出真实 key。
hook 不是正式实现的必要步骤。
当前稳定路径是运行时内存扫描 codec context，并用 HMAC 验证候选 key。
```

### 问题 2：意思是我们的实现不需要 hook，对吗？只是分析的过程中用到了 hook？

回答：

```text
对。
当前正式实现不需要 hook。
hook 主要是分析阶段用来验证判断。
```

最终代码走的是这条路线：

```text
枚举 Weixin.exe 进程
-> 找到加载 Weixin.dll 的主进程
-> 读取运行时内存
-> 扫描符合 SQLCipher codec context 形状的对象
-> 读取 holder / key buffer
-> masked_key XOR fixed_mask
-> 用目标 DB 的 page HMAC 验证
-> 返回 verified enc_key
```

这条路线不需要：

```text
DebugActiveProcess
硬件断点
修改线程上下文
等待微信刚好访问某个 DB page
```

所以工程结论是：

```text
hook 用于分析验证。
运行时结构扫描用于正式提取。
HMAC 验证用于最终判定。
```

## 17. 最终结论

新版 Windows 微信数据库 key 的核心变化是：

```text
key 不再直接出现，而是藏在 SQLCipher codec context 的 masked key buffer 中。
```

有效提取流程是：

```text
扫描 codec context
读取 holder/key buffer
masked_key XOR fixed_mask
用 DB page HMAC 验证
得到真正 SQLCipher enc_key
```

本次实测：

```text
message_0.db: key found, decrypted successfully
20 个 DB: 当前进程拿到 19 个 verified candidates
19 个 DB: decrypted successfully
```

这说明新版路线已经成立，并且已接入 `ksana` 正式解密流程。

## 18. 微信 4.2.0.53 更新：Config.Cipher 混淆 blob

本机微信升级到 `4.2.0.53` 后，4.1.10.53 的 codec-context 方案失效：

- 旧 32 字节 codec mask `55e89c9f...2a33adaf` 在新版 `Weixin.dll` 中已经不存在。
- 按旧结构扫描运行中的 4.2.0.53 进程仍能命中大量形状相似的候选上下文，但 raw buffer、旧 mask、新 mask 都无法通过 HMAC 验证。
- 说明 4.2 的运行时代码不再把可验证 key 以 4.1 的结构暴露在内存里。

### 18.1 新路径：WCDB Config.Cipher blob

从 4.1.10 起，WCDB 运行时会缓存 `com.Tencent.WCDB.Config.Cipher` 配置对象。该对象中的配置 blob
在内存里是 XOR 混淆状态，解混淆后是标准的 SQLCipher key/salt 字面量：

```text
blob[i] ^ config_cipher_mask[i % 32]
-> x'<64 hex enc_key><32 hex salt>'
```

固定 32 字节 mask：

```text
d2c7442458020000004889442450488b450048844c2448488944254048584c24
```

该常量在 `Weixin.dll` 4.2.0.53 中位于 `.rdata`，有两处拷贝：

```text
file=0x92f4630 rva=0x92f5230
file=0x92f46d0 rva=0x92f52d0
```

（image base `0x180000000`，VA = base + RVA。）

4.2.0.53 实测：

- 进程内存中共扫到 9 个可解混淆的 blob。
- 其中 8 个解出的 key 通过 SQLCipher page 1 HMAC 验证并匹配本地数据库
  （`contact.db`、`contact_fts.db`、`favorite.db`、`head_image.db`、`message_fts.db`、
  `message_resource.db`、`solitaire.db`、`weclaw.db`）。
- 剩余 1 个 blob 的 salt 没有匹配到当前本地库，可能是其它账号/历史状态的数据。

缺点：只有被微信进程加载过的数据库才有对应的 Config.Cipher blob；未加载的库暂时扫不到，
等微信访问该库后再扫描即可。

### 18.2 正式接入

`src/core/key_finder.cpp` 的 `database_key_search` 在扫描进程内存时同时识别两种字面量：

```text
明文    x'<key><salt>'
混淆    x'<key><salt>' XOR config_cipher_mask（逐字节循环）
```

旧 4.1.10.53 的 `codec_context_key_search` 继续保留，作为老客户端的兼容回退，
但只在字面量扫描没有解出任何已验证 key 时才会运行。扫描范围也收窄为加载了
`Weixin.dll` / `WeChatWin.dll` / `WeChat.dll` 的主进程，跳过 `WeChatAppEx.exe` 等
渲染/小程序子进程；混淆字面量的前缀先按固定字节比较再解码，避免对整块内存逐字节做
取模运算。优化后 Release 下全套 20 个数据库的扫描+解密约 2.5 秒。最终仍由
`validate_key(db, candidate)` 做 page 1 HMAC 验证，通过后才返回。

端到端验证命令（`--key-cache` 指向一个空缓存以强制走进程内存扫描）：

```powershell
.\build_ui\examples\Debug\verify_dbs.exe `
  --key-cache .tmp\empty_cache.txt `
  --output-dir .tmp\verify_out `
  "C:\Users\<user>\Documents\xwechat_files\<account>\db_storage\contact\contact.db"
```

实测输出：

```text
verified candidates: 1
decrypted contact.db -> .tmp\verify_out\contact.db.sqlite
decrypted count: 1
```

静态核对新版本 mask 位置：

```powershell
.\build_ui\examples\Debug\analyze_weixin_sqlcipher.exe --mask
```

该工具会自动发现 `D:/Weixin/<版本>/Weixin.dll` 中最新版本，并同时报告旧 codec mask
和新 config-cipher mask 是否存在于 DLL 中。

### 18.3 版本升级时的排查顺序

如果后续微信升级后 HMAC 不再通过：

1. 用 `analyze_weixin_sqlcipher.exe --mask` 确认 config-cipher mask 是否还在 DLL 中。
2. 若 mask 变了，在 `Weixin.dll` 的 `.rdata` 中寻找新的 32 字节常量（它通常仍位于
   `com.Tencent.WCDB.Config.Cipher` 字符串附近的常量区，或被 `xorps xmm, [rip+disp]` /
   `lea r8, [rip+disp]` 引用）。
3. 用运行中的微信进程内存验证：对内存里所有可能的 blob 位置尝试 XOR 新 mask，
   看是否得到 `x'<96 hex>'` 并通过 page 1 HMAC。
4. 更新 `src/core/key_finder.cpp` 中的 `config_cipher_mask` 并重新跑 `verify_dbs`。
