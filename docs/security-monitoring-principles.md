# Windows 桌面软件安全监控与防护工程笔记

本文用于安全研究和防守视角学习，解释 Windows 桌面软件如何观察、审计和响应异常进程访问、文件读取、数据复制和外联行为。它不提供隐藏访问、绕过监控、规避检测或逃避审计的实现步骤、代码和操作清单。

## 适用边界

本文适合用于：

```text
1. 理解安全产品如何观察本机行为。
2. 分析数据导出、取证、个人数据迁移工具会产生哪些可观测信号。
3. 设计透明、只读、低干扰、可审计的软件行为。
4. 建立安全研究中的合规边界。
```

本文不用于：

```text
1. 绕过软件自我保护。
2. 隐藏进程、隐藏文件访问或隐藏网络访问。
3. 逃避 EDR、杀毒、审计或日志系统。
4. 注入目标进程、篡改目标进程或规避进程监控。
```

## 一、核心模型：信号与观测

安全监控的核心，是围绕“可观测信号”建立稳定、低误报、可解释的防护链路。

任何程序在系统中运行，都会留下行为信号。安全产品、目标软件自我保护模块、系统审计工具会从不同层面收集这些信号，并把它们关联成行为链路。

典型信号包括：

```text
进程信号：
  进程创建、父子进程关系、命令行参数、模块加载、权限变化。

内存信号：
  打开其他进程句柄、读取进程内存、写入进程内存、修改内存页保护。

文件信号：
  打开敏感文件、复制数据库、读取 WAL/SHM、批量扫描目录、创建导出文件。

系统 API 信号：
  调用调试、进程、文件、注册表、网络、加密相关 API。

网络信号：
  访问域名、TLS 握手特征、User-Agent、代理行为、请求频率。

权限信号：
  管理员权限、调试权限、令牌提升、完整性级别变化。

时序信号：
  短时间大量读取、固定轮询、周期性扫描、异常高频调用。

数据残留：
  解密后的数据库、明文 key、缓存文件、日志、临时文件、崩溃转储。
```

防守方不会只看单个点，而是把多个信号串起来看。例如：

```text
发现微信目录
-> 打开微信进程
-> 读取进程内存
-> 验证数据库 key
-> 解密数据库
-> 批量导出聊天记录或媒体
```

每一步单独看可能都有正常用途，但组合起来就是一个明确的数据访问链路。

## 二、监控通常在哪里发生

### 用户态监控

用户态监控通常通过系统 API、进程模块、服务进程或应用自身逻辑进行观察。

常见观察点：

```text
1. 进程列表和进程命令行。
2. 模块加载列表。
3. 文件打开、读写、删除行为。
4. 网络请求行为。
5. 关键 API 调用。
6. 应用自身的数据文件访问记录。
```

特点：

```text
优点：部署容易，能理解应用语义。
缺点：容易受权限、进程隔离和完整性边界影响。
```

### 内核态监控

内核态监控更接近系统资源访问本身，常用于 EDR、杀毒、DLP、企业审计。

常见观察点：

```text
1. 进程和线程创建。
2. 句柄打开。
3. 文件系统过滤。
4. 注册表访问。
5. 网络连接。
6. 驱动加载。
7. 内存映射和页保护变化。
```

特点：

```text
优点：可见性强，更难被普通用户态程序绕过。
缺点：误报成本高，需要把低层事件关联成高层语义。
```

### 应用自保护

应用可以检测自己是否被异常访问。

常见观察点：

```text
1. 是否被调试。
2. 是否有异常模块加载。
3. 是否有外部进程打开高权限句柄。
4. 数据文件是否被异常读取。
5. 配置、缓存、数据库是否被复制。
6. 网络请求是否偏离正常客户端行为。
```

应用自保护更关注“是否有人在读我的东西”，而安全产品更关注“这个行为是否对系统或数据安全有风险”。

## 三、检测逻辑的层次

检测一般不是一个规则，而是一组层次化判断。

### 单点规则

单点规则直接看一个事件。

示例：

```text
进程 A 调用了 ReadProcessMemory 读取进程 B。
进程 A 打开了某个敏感数据库文件。
进程 A 请求了调试权限。
```

优点是简单直接，缺点是误报多。

### 行为链路

行为链路把多个事件串起来。

示例：

```text
枚举数据库路径
-> 打开目标进程
-> 读取内存
-> 读取加密数据库
-> 生成明文 SQLite
```

行为链路比单点规则更可靠，因为它描述的是完整意图。

### 基线偏离

基线偏离比较“平时”和“现在”。

示例：

```text
某工具平时不访问微信目录，今天突然批量读取 db_storage。
某进程平时不打开其他进程，今天开始读取 Weixin.exe 内存。
某用户平时不导出大量图片，今天短时间创建大量媒体文件。
```

基线检测适合企业环境，也适合发现慢速、分阶段的异常行为。

### 风险评分

风险评分会把多个弱信号叠加。

示例：

```text
读取敏感文件：+20
读取进程内存：+40
短时间批量导出：+20
无代码签名：+10
命令行包含敏感路径：+10

总分超过阈值后告警。
```

这类方式常用于 EDR 和企业审计。

## 四、检测对抗的防守视角

从抽象层面看，规避检测通常围绕以下目标展开：

```text
减少信号：少产生高风险事件。
伪装信号：让行为看起来像正常软件。
分散信号：降低短时间峰值。
转移信号：把在线行为转为离线行为。
干扰观测：让监控难以看到完整链路。
破坏关联：让多个事件难以被归因到同一意图。
```

这些思路可以作为防守建模材料，但在实际实现中很容易变成规避监控或隐藏访问，因此本文不提供对应实现，本项目也不实现这类能力。

防守方的应对思路是：

```text
1. 不依赖单点信号。
2. 组合进程、文件、网络、权限、时序事件。
3. 建立用户和进程行为基线。
4. 对高价值数据访问保留审计。
5. 对敏感链路做明确授权和提示。
6. 关注最终数据流向，而不是只关注某个 API。
```

## 五、数据导出工具的风险面

像个人数据导出、备份、取证、迁移工具，本身可能是正当用途，但会天然触发敏感信号。

典型风险面：

```text
1. 读取应用私有数据库。
2. 读取正在运行的应用进程内存。
3. 扫描本地用户目录。
4. 解密加密数据库。
5. 输出明文聊天、联系人、媒体文件。
6. 访问外部 CDN 下载媒体。
7. 保存中间文件和临时文件。
```

这些行为应当被设计成“透明、最小、可审计”。

推荐原则：

```text
只读：
  不修改原始数据库、不修改目标进程、不写回应用目录。

离线：
  优先复制快照后分析，减少对 live DB 的影响。

显式：
  明确告诉用户读取了什么、输出到哪里。

最小化：
  只读取完成任务所需的数据。

可清理：
  明确生成文件、缓存文件、临时文件的位置。

可追溯：
  记录导出时间、输入路径、输出路径和处理结果。

不保存敏感 key：
  默认不持久化 key；如需保存，必须显式确认并加密。
```

## 六、本项目当前行为边界

当前 `ksana` 的目标是用户授权下的本机数据恢复、导出和研究。

当前行为：

```text
1. 自动发现微信数据库路径。
2. 扫描本机微信进程内存寻找候选 key。
3. 用数据库 page 1 HMAC 验证 key。
4. 解密数据库到本项目输出目录。
5. 离线读取 SQLite。
6. 导出消息、群成员、朋友圈和媒体。
```

当前明确不做：

```text
1. 不注入微信进程。
2. 不 Hook 微信 API。
3. 不修改微信进程内存。
4. 不修改微信数据库原文件。
5. 不隐藏进程、文件或网络访问。
6. 不绕过安全产品或应用自保护。
7. 不实现反检测、规避监控或逃避审计。
```

这个边界很重要。它让项目更接近“透明数据导出/取证工具”，而不是“隐藏式访问工具”。

## 七、防守友好的实现建议

后续实现功能时，建议遵循这些工程约束。

### 访问数据库

```text
1. 默认只读打开数据库。
2. 对 live DB 优先复制到输出目录后读取。
3. 不在原目录生成辅助文件。
4. WAL 合并失败时回退，不污染输出。
5. quick_check 或完整性检查失败时明确报告。
```

### 访问进程内存

```text
1. 只在用户明确执行 key 查找时打开目标进程。
2. 尽快释放进程句柄。
3. 不请求超过需要的权限。
4. 不写入目标进程。
5. 不注入模块。
6. 不持久保存扫描到的 raw key。
```

### 输出数据

```text
1. 输出目录明确，默认在项目 build/ 或用户指定目录。
2. 输出文件名可追踪来源，但避免泄漏不必要隐私。
3. 日志记录成功、失败、跳过和回退原因。
4. 对明文数据库、图片、媒体给出清理建议。
```

### 网络下载

```text
1. 明确哪些 URL 被访问。
2. 单个下载失败不影响整批导出。
3. 对 HTTPS -> HTTP fallback 做显式选项。
4. 默认不上传用户数据。
5. 不伪造官方客户端身份。
```

## 八、Windows 桌面软件防护方案

本节面向正在开发 Windows 桌面软件的防护侧工程。目标是发现和审计“进程被异常访问”和“数据文件被异常读取、复制、导出”等风险，不讨论绕过监控、隐藏行为或规避软件保护。

### 1. 威胁模型

先明确要保护什么、攻击者处在什么位置、可以做什么、不能做什么。

资产：

```text
1. 用户数据文件：数据库、缓存、配置、导出文件、附件、媒体。
2. 运行时敏感数据：会话密钥、访问 token、解密后的内存对象。
3. 业务状态：登录态、授权状态、支付状态、风控状态。
4. 完整性资产：程序文件、插件、脚本、更新包。
5. 审计资产：日志、告警、取证记录。
```

攻击者能力分层：

```text
普通同用户进程：
  与你的应用运行在同一用户上下文，可以读取用户可访问文件，可以尝试打开你的进程。

管理员进程：
  拥有更高权限，可以访问更多进程和文件，也可能加载驱动或修改系统配置。

恶意插件或脚本：
  运行在你的应用信任边界内部，风险更高，需要插件隔离和最小权限。

本地调试者：
  可以使用调试器、转储工具、系统监控工具观察进程。

企业安全产品：
  不是攻击者，但会观察进程、文件、网络行为；你的软件应当能解释自己的敏感操作。
```

重点风险场景：

```text
1. 外部进程获取 PROCESS_VM_READ 权限后读取内存。
2. 外部进程获取 PROCESS_CREATE_THREAD / PROCESS_VM_WRITE 权限后尝试注入。
3. 敏感数据库被直接打开、复制、压缩或上传。
4. WAL/SHM 等旁路文件被复制，导致只监控主数据库的策略漏报。
5. 导出目录出现大量明文文件。
6. 异常进程访问媒体缓存、附件目录或配置目录。
7. 短时间内出现“读内存 + 读文件 + 网络上传”的组合链路。
```

安全目标：

```text
1. 尽早发现高风险访问。
2. 留下可追溯审计记录。
3. 对普通误用给出用户提示。
4. 对高风险行为触发告警或降级保护。
5. 不依赖单点信号，尽量做链路关联。
```

### 2. 可观测事件

防护设计应把可观测事件分成进程、文件、网络、权限、完整性、应用语义六类。

进程相关：

```text
process_started:
  新进程启动，记录父进程、命令行、签名、路径。

process_access:
  外部进程尝试打开你的进程，记录访问掩码。

remote_thread:
  外部进程在你的进程内创建线程。

module_loaded:
  你的进程加载了新模块，记录路径、签名、哈希。

debug_state_changed:
  发现调试器附加或调试端口变化。
```

文件相关：

```text
sensitive_file_opened:
  敏感文件被打开，记录进程、路径、访问权限、共享模式。

sensitive_file_read:
  敏感文件发生读取，记录偏移、长度、调用进程。

sensitive_file_copied:
  可通过读取源文件 + 创建相似大小目标文件推断。

sensitive_file_written:
  应用数据、日志或配置被写入。

bulk_export:
  短时间生成大量导出文件、图片、压缩包或 SQLite 副本。
```

网络相关：

```text
network_connect:
  进程建立外联连接，记录域名、IP、端口、协议。

large_upload:
  短时间上传大量数据。

unusual_destination:
  访问不在业务白名单中的域名或 IP。
```

权限和身份：

```text
privilege_enabled:
  进程启用 SeDebugPrivilege 等敏感权限。

integrity_level_changed:
  完整性级别异常。

token_anomaly:
  令牌用户、组、权限不符合基线。
```

完整性：

```text
binary_modified:
  程序文件或插件哈希变化。

signature_invalid:
  模块签名无效、过期或不可信。

config_tampered:
  安全相关配置被修改。
```

应用语义：

```text
login_state_changed:
  登录态变化。

export_started:
  用户主动导出。

backup_started:
  用户主动备份。

security_mode_changed:
  用户关闭保护、关闭审计或修改敏感策略。
```

### 3. Windows 可用方案

不同方案的可见性、成本和部署难度不同。工程上通常组合使用，而不是只选一个。

方案选型矩阵：

```text
方案                     主要覆盖面                         部署成本     适合阶段
Windows API              应用内自检、目录变化、弱信号         低           原型和基础审计
Windows Security Audit   对象访问审计、合规留痕               中           企业和受控环境
ETW                      低开销系统事件、行为链路             中           产品化遥测
Sysmon                   快速采集进程、文件、网络安全事件     中           实验室和企业观察
WFP                      网络连接、上传、域名/IP 策略          高           网络外传控制
Minifilter               文件打开、读取、写入、复制链路       高           高价值文件保护
Object Callback          进程/线程句柄访问                    高           高价值进程保护
EDR / DLP / SIEM         多源关联、企业策略、集中告警          高           企业级防护
```

推荐落地顺序：

```text
1. 应用内审计和明确日志字段。
2. Sysmon/ETW 做实验室观察，验证事件和误报。
3. Windows 对象访问审计或企业 EDR 接入。
4. 确有强需求时，再评估 WFP、Minifilter、Object Callback 等内核能力。
```

#### Windows API

适合应用内自检、轻量审计、用户态辅助判断。

可用能力：

```text
1. GetCurrentProcessId / OpenProcessToken:
   获取自身 PID、令牌和权限状态。

2. CheckRemoteDebuggerPresent / IsDebuggerPresent:
   观察调试状态。只能作为弱信号，不能作为唯一判断。

3. GetModuleHandle / EnumProcessModules:
   枚举自身模块，检查异常 DLL、路径和签名。

4. ReadDirectoryChangesW:
   观察目录中文件创建、删除、重命名、写入变化。

5. Windows Security Auditing:
   配合 SACL 审计对象访问，产生 4656、4663 等安全事件。
```

局限：

```text
1. 应用内用户态代码通常无法可靠知道所有外部 ReadProcessMemory 调用。
2. 文件系统 watcher 主要看到变更，不可靠捕捉纯读取。
3. 调试检测容易误报，也可能被合法调试工具触发。
4. 用户态轮询成本高，且不适合做强安全边界。
```

#### ETW

ETW 适合低开销事件采集和行为关联。

常见来源：

```text
Microsoft-Windows-Kernel-Process:
  进程、线程、镜像加载等事件。

Microsoft-Windows-Kernel-File:
  文件 I/O 相关事件，适合审计读取、写入、创建。

Microsoft-Windows-Kernel-Network:
  网络连接和流量相关事件。

Microsoft-Windows-Threat-Intelligence:
  在部分系统和权限条件下提供更安全相关的遥测。

自定义 ETW Provider:
  你的应用主动上报业务安全事件，如导出、备份、登录、策略变更。
```

建议：

```text
1. 用 ETW 做行为链路，而不是只做单点告警。
2. 应用自身应提供自定义 ETW 事件，方便企业环境采集。
3. ETW 采集服务应与 UI 进程分离，避免 UI 卡顿影响审计。
```

#### Sysmon

Sysmon 适合快速建立实验室级和企业级观察能力。

重点事件：

```text
Event ID 1:
  Process Create，观察可疑工具启动、命令行和父子关系。

Event ID 7:
  Image Loaded，观察进程模块加载。

Event ID 8:
  CreateRemoteThread，观察远程线程创建。

Event ID 10:
  ProcessAccess，观察外部进程访问目标进程。

Event ID 11:
  FileCreate，观察导出文件、复制文件、快照文件创建。

Event ID 15:
  FileCreateStreamHash，观察 Alternate Data Stream。

Event ID 22:
  DNS Query，观察可疑域名解析。

Event ID 3:
  Network Connection，观察网络连接。
```

Sysmon 适合回答：

```text
1. 谁打开了我的进程？
2. 谁创建了远程线程？
3. 谁生成了明文导出文件？
4. 谁访问了异常网络目标？
```

Sysmon 不适合单独回答：

```text
1. 每一次文件读取的完整内容。
2. 所有纯读取型复制行为。
3. 所有内存读取细节。
```

#### WFP

Windows Filtering Platform 适合网络访问控制和网络审计。

适用场景：

```text
1. 限制你的应用只能访问业务白名单域名或 IP。
2. 发现非预期进程上传你的数据。
3. 记录大流量上传、异常端口、异常协议。
4. 结合进程路径、签名、用户和目标地址做网络策略。
```

局限：

```text
1. WFP 解决网络层问题，不直接解决文件读取。
2. 如果数据已经被其他合法进程读取，WFP 只能在外传阶段发现。
3. 域名和 TLS SNI 在部分场景下不可见或不稳定，需要结合 DNS/代理日志。
```

#### Minifilter

文件系统 Minifilter 是检测敏感文件被打开、读取、复制的强方案。

可观察事件：

```text
IRP_MJ_CREATE:
  文件打开，能看到访问权限、共享模式、创建选项。

IRP_MJ_READ:
  文件读取，能看到读取长度、偏移和调用进程上下文。

IRP_MJ_WRITE:
  文件写入。

IRP_MJ_SET_INFORMATION:
  重命名、删除、截断等元数据操作。

IRP_MJ_CLEANUP / IRP_MJ_CLOSE:
  句柄关闭，可汇总一次文件会话的读取字节数。
```

适用场景：

```text
1. 保护高价值数据库、密钥文件、缓存目录。
2. 识别非白名单进程打开敏感文件。
3. 统计短时间大量读取。
4. 发现 DB + WAL + SHM 成组复制。
```

工程注意：

```text
1. Minifilter 属于内核驱动，稳定性要求高。
2. 不要在 I/O 路径做耗时操作。
3. 用户态策略服务和内核驱动要有清晰协议。
4. 默认先审计，再谨慎阻断。
5. 阻断策略必须有白名单和恢复通道。
```

#### Object Callback

如果你要防护进程句柄访问，内核对象回调是重要方案。

可用机制：

```text
ObRegisterCallbacks:
  在进程和线程句柄创建/复制时观察或调整访问权限。
```

适合检测：

```text
1. 外部进程请求 PROCESS_VM_READ。
2. 外部进程请求 PROCESS_VM_WRITE。
3. 外部进程请求 PROCESS_CREATE_THREAD。
4. 外部进程请求 PROCESS_DUP_HANDLE。
5. 外部进程请求 PROCESS_QUERY_INFORMATION。
```

工程注意：

```text
1. 这是内核驱动能力，不适合放在普通 Qt UI 进程里。
2. 需要代码签名、驱动部署、兼容性测试。
3. 先审计再阻断，避免误伤辅助功能、输入法、截图、企业安全软件。
4. 记录访问掩码时要同时记录源进程、目标进程、签名和用户。
```

### 4. 检测进程被访问

需要区分“句柄获取”和“具体内存读取”。

```text
OpenProcess:
  重点检测句柄创建时请求的访问权限。

ReadProcessMemory:
  用户态目标进程通常不能可靠逐次感知；防守上一般通过句柄权限、
  ETW/EDR 遥测、内核回调和行为链路推断。

CreateRemoteThread:
  可通过 Sysmon Event ID 8、ETW 线程事件、内核线程通知或 EDR 观察。
```

高风险访问掩码：

```text
PROCESS_VM_READ:
  可读取目标进程内存。

PROCESS_VM_WRITE:
  可写入目标进程内存。

PROCESS_VM_OPERATION:
  可在目标进程分配、释放或修改内存。

PROCESS_CREATE_THREAD:
  可在目标进程创建线程。

PROCESS_DUP_HANDLE:
  可复制句柄，常用于间接访问。

PROCESS_QUERY_INFORMATION / PROCESS_QUERY_LIMITED_INFORMATION:
  可查询目标进程信息，单独不一定危险，但可作为链路信号。

PROCESS_ALL_ACCESS:
  高风险，应重点审计。
```

检测策略：

```text
1. 用 Sysmon Event ID 10 观察 ProcessAccess。
2. 用内核 ObRegisterCallbacks 在句柄创建时审计或降权。
3. 用 ETW/EDR 观察远程线程、模块加载、内存保护变化。
4. 应用内记录自身安全状态，例如调试状态、异常模块、导出状态。
5. 将“进程访问 + 文件访问 + 网络上传”组合成链路告警。
```

示例 Sysmon 片段：

```xml
<ProcessAccess onmatch="include">
  <TargetImage condition="end with">YourApp.exe</TargetImage>
</ProcessAccess>

<CreateRemoteThread onmatch="include">
  <TargetImage condition="end with">YourApp.exe</TargetImage>
</CreateRemoteThread>
```

处置建议：

```text
低风险：
  已知签名工具、辅助功能、企业安全软件，只记录。

中风险：
  未知进程请求 PROCESS_QUERY_INFORMATION + PROCESS_VM_READ，提示用户或提高审计级别。

高风险：
  未知进程请求 VM_WRITE / VM_OPERATION / CREATE_THREAD，触发告警，可进入保护模式。

严重：
  进程访问后出现敏感文件复制或网络上传，触发高优先级告警。
```

### 5. 检测数据文件被异常打开、读取、复制

文件防护的关键是把“打开”“读取”“复制结果”分开看。

打开：

```text
检测 IRP_MJ_CREATE 或安全审计 4656。
记录 DesiredAccess、ShareAccess、CreateDisposition、进程信息。
```

读取：

```text
检测 IRP_MJ_READ 或 ETW 文件 I/O。
记录读取偏移、长度、累计读取字节数、读取持续时间。
```

复制：

```text
复制通常表现为：
  1. 源敏感文件被大量读取。
  2. 目标位置创建相似大小文件。
  3. 短时间内出现压缩、上传或重命名。

建议用链路推断，不要只依赖文件名。
```

敏感文件范围：

```text
1. 主数据库：*.db、*.sqlite。
2. 旁路文件：*-wal、*-shm、*.log。
3. 密钥和 token：*.key、*.pem、*.pfx、配置中的 secret。
4. 缓存和附件：cache、media、attach、avatar。
5. 导出目录：jsonl、csv、zip、图片、视频。
```

检测方案选择：

```text
轻量：
  ReadDirectoryChangesW / QFileSystemWatcher 观察创建、写入、删除。

中等：
  Windows 对象访问审计 + SACL，收集 4656/4663。

专业：
  文件系统 Minifilter，记录打开和读取。

企业：
  EDR/DLP/SIEM 关联文件、进程、网络事件。
```

异常模式：

```text
1. 非白名单进程打开敏感数据库。
2. 非业务时间批量读取。
3. DB、WAL、SHM 被连续读取。
4. 读取后立即创建 zip、jsonl、sqlite 副本。
5. 读取后出现外联上传。
6. 读取速率远高于正常业务路径。
```

### 6. 审计日志字段设计

建议采用 JSON Lines，方便追加、容错和接入 SIEM。

通用字段：

```text
schema_version:
  日志结构版本。

event_id:
  唯一事件 ID。

timestamp:
  ISO-8601 时间，建议带时区。

event_type:
  process_access、file_open、file_read、network_connect、alert 等。

severity:
  info、low、medium、high、critical。

action:
  observed、allowed、denied、degraded、alerted。

result:
  success、failed、blocked、skipped。

reason:
  判定原因或失败原因。
```

主体字段：

```text
source_pid:
  访问发起进程 PID。

source_process:
  访问发起进程路径。

source_command_line:
  命令行，必要时脱敏。

source_user:
  用户 SID 或用户名。

source_integrity:
  完整性级别。

source_signature:
  签名状态、发布者、证书摘要。

source_hash:
  文件哈希。
```

目标字段：

```text
target_pid:
  被访问进程 PID。

target_process:
  被访问进程路径。

target_file:
  被访问文件路径。

target_object_type:
  process、thread、file、registry、network。

desired_access:
  请求访问掩码。

granted_access:
  实际授予访问掩码。
```

文件字段：

```text
file_path:
  文件路径。

file_size:
  文件大小。

file_hash:
  可选，注意性能。

read_offset:
  读取偏移。

read_size:
  本次读取大小。

read_total:
  会话累计读取大小。

share_mode:
  文件共享模式。

create_disposition:
  创建/打开方式。
```

链路字段：

```text
correlation_id:
  同一行为链路 ID。

session_id:
  应用会话 ID。

policy_id:
  命中的策略 ID。

risk_score:
  风险分。

matched_rules:
  命中的规则列表。
```

隐私字段处理：

```text
1. 默认不记录明文业务内容。
2. 路径可按用户目录脱敏。
3. URL 可保留域名和路径摘要，隐藏 query token。
4. 不记录密钥、token、cookie。
5. 高敏字段需要单独开关和加密存储。
```

### 7. 告警策略

告警策略要降低误报，并尽量解释“为什么告警”。

单点告警：

```text
1. 未知进程请求 PROCESS_ALL_ACCESS。
2. 未知进程请求 PROCESS_CREATE_THREAD。
3. 非白名单进程打开密钥文件。
4. 程序目录中的模块签名无效。
```

链路告警：

```text
1. 进程访问 + 敏感文件读取。
2. 敏感文件读取 + 大量导出文件创建。
3. 敏感文件读取 + 压缩包创建 + 网络上传。
4. 调试状态变化 + 敏感数据访问。
```

基线告警：

```text
1. 非工作时间大量读取。
2. 新进程首次访问敏感目录。
3. 读取速率超过历史 P95。
4. 访问路径超过正常业务范围。
```

风险分示例：

```text
未知进程：+10
无签名或签名无效：+15
请求 PROCESS_VM_READ：+25
请求 PROCESS_CREATE_THREAD：+40
读取敏感数据库：+30
读取 DB + WAL + SHM：+20
创建明文导出文件：+20
网络上传：+30
命中用户确认的合法备份窗口：-40
已签名白名单进程：-30
```

处置分级：

```text
info:
  只记录，不打扰用户。

low:
  写审计日志，后台汇总。

medium:
  UI 提示用户确认，增加采样和日志。

high:
  进入保护模式，暂停敏感操作，要求用户确认。

critical:
  阻断或退出敏感会话，保留现场日志，提示用户处理。
```

告警内容应包括：

```text
1. 谁访问了什么。
2. 请求了什么权限。
3. 为什么被判定异常。
4. 是否已阻断或只是记录。
5. 用户可以做什么。
6. 日志保存在哪里。
```

### 8. C++/Qt 工程防护架构

建议把 UI、业务、审计、策略、系统采集拆开，避免所有逻辑堆在主窗口里。

推荐组件：

```text
Qt UI Process:
  展示状态、授权提示、告警、设置页。

Core Library:
  业务读写、加密、数据模型、导出逻辑。

Security Policy Engine:
  输入事件，输出 allow/audit/warn/block/degrade 决策。

Audit Logger:
  统一写 JSONL、ETW 或 Windows Event Log。

Telemetry Service:
  可选独立服务，负责 ETW/Sysmon/系统审计事件消费。

Kernel Driver:
  可选，仅在确实需要 Minifilter 或 ObRegisterCallbacks 时引入。
```

接口建议：

```cpp
enum class security_severity {
  info,
  low,
  medium,
  high,
  critical,
};

enum class security_decision {
  allow,
  audit,
  warn,
  block,
  degrade,
};

struct security_event {
  std::string type;
  security_severity severity = security_severity::info;
  std::string source_process;
  std::string target;
  std::uint64_t desired_access = 0;
  std::uint64_t bytes = 0;
  bool sensitive = false;
};

class security_policy {
public:
  virtual ~security_policy() = default;
  virtual security_decision evaluate(const security_event& event) const = 0;
};

class audit_sink {
public:
  virtual ~audit_sink() = default;
  virtual void write(const security_event& event, security_decision decision) = 0;
};
```

Qt 集成建议：

```text
1. UI 线程只显示告警，不做阻塞式安全检测。
2. 文件和 ETW 采集放到 worker thread 或独立服务。
3. 使用信号槽传递结构化事件，不传裸指针。
4. 日志写入使用队列，避免 I/O 卡住 UI。
5. 安全策略变更需要持久化并记录审计。
6. 告警弹窗要限频，避免打扰用户或被大量事件淹没。
```

C++ 资源管理建议：

```text
1. HANDLE 用 RAII 包装，析构时 CloseHandle。
2. 驱动、ETW session、WFP engine handle 都要明确所有权。
3. 不在公共接口返回裸拥有指针。
4. 可选值用 std::optional。
5. 日志事件用值类型传递，避免悬垂引用。
6. 后台线程停止要有明确生命周期和 join。
```

Win32 `HANDLE` 的 RAII 包装示例：

```cpp
#ifdef _WIN32
#include <windows.h>

#include <utility>

class unique_handle {
public:
  unique_handle() = default;
  explicit unique_handle(HANDLE handle) noexcept : handle_(handle) {}

  ~unique_handle() {
    if (valid()) {
      CloseHandle(handle_);
    }
  }

  unique_handle(const unique_handle&) = delete;
  unique_handle& operator=(const unique_handle&) = delete;

  unique_handle(unique_handle&& other) noexcept : handle_(std::exchange(other.handle_, nullptr)) {}

  unique_handle& operator=(unique_handle&& other) noexcept {
    if (this != &other) {
      if (valid()) {
        CloseHandle(handle_);
      }
      handle_ = std::exchange(other.handle_, nullptr);
    }
    return *this;
  }

  HANDLE get() const noexcept { return handle_; }
  bool valid() const noexcept { return handle_ != nullptr && handle_ != INVALID_HANDLE_VALUE; }

private:
  HANDLE handle_ = nullptr;
};
#endif
```

这类包装只表达资源所有权，避免泄漏；它不是访问绕过或隐藏机制。

### 9. 合法测试用例

测试用例应验证检测和审计能力，不包含隐藏、绕过或规避技巧。

进程访问测试：

```text
1. 使用受控测试工具以普通查询权限打开你的测试进程。
   期望：记录 process_access，severity=low。

2. 使用受控测试工具请求 PROCESS_VM_READ 打开测试进程。
   期望：记录 process_access，severity=medium 或 high。

3. 使用已签名白名单工具访问测试进程。
   期望：记录但降级，不误报 critical。

4. 模拟远程线程创建事件。
   期望：Sysmon/ETW/策略层产生 high 或 critical 告警。
```

文件访问测试：

```text
1. 白名单进程正常打开数据库。
   期望：allow + audit。

2. 未知测试进程只读打开敏感数据库。
   期望：file_open 告警。

3. 未知测试进程顺序读取 DB、WAL、SHM。
   期望：触发组合规则。

4. 读取后在临时目录创建同等大小副本。
   期望：触发 suspected_copy。

5. 批量创建导出文件。
   期望：触发 bulk_export。
```

网络测试：

```text
1. 应用访问业务白名单域名。
   期望：记录 info。

2. 测试进程在读取敏感文件后连接非白名单域名。
   期望：触发链路告警。

3. 大文件上传模拟。
   期望：触发 large_upload。
```

审计测试：

```text
1. 日志目录不存在。
   期望：创建失败有明确错误，不静默丢审计。

2. 日志文件只读。
   期望：应用提示审计不可写。

3. 高频事件。
   期望：日志队列不阻塞 UI，告警限频生效。

4. 隐私字段。
   期望：token、cookie、密钥不写入日志。
```

策略测试：

```text
1. 命中白名单。
   期望：降低风险分。

2. 命中多个弱信号。
   期望：组合后升级告警。

3. 用户确认合法备份窗口。
   期望：同类事件在窗口期内降级，但仍保留审计。

4. 保护模式开启。
   期望：敏感导出暂停或要求二次确认。
```

测试数据建议：

```text
1. 使用专门的测试数据库，不使用真实用户数据。
2. 使用临时目录作为敏感目录。
3. 使用本地 HTTP 测试服务模拟网络，不上传真实数据。
4. 每次测试后清理输出，并保留审计日志用于断言。
```

## 九、防护侧落地设计

本节从“如何增强软件防护能力”的角度，给出可落地的审计、告警和工程设计。示例代码用于记录、观察和解释敏感行为，不用于隐藏、绕过或规避监控。

### 事件模型

安全审计的第一步，是把敏感操作统一建模成事件。

推荐事件字段：

```text
timestamp:
  事件发生时间，建议使用 UTC 或带时区的 ISO-8601。

event:
  事件名称，例如 database_discovered、process_scan_started。

severity:
  info、warning、error。

operation:
  操作类型，例如 read_database、scan_process_memory、decrypt_database。

subject:
  执行操作的主体，例如当前进程名、PID、用户。

target:
  被访问对象，例如数据库路径、进程名、URL。

result:
  success、failed、skipped、rolled_back。

reason:
  失败、跳过、回退原因。

bytes:
  读取、写入、下载或导出的字节数。

output:
  生成文件或目录。

sensitive:
  是否涉及敏感数据。
```

示例 JSON Lines：

```jsonl
{"timestamp":"2026-05-28T10:15:20+08:00","event":"database_discovered","severity":"info","operation":"discover_database","target":"C:\\Users\\Alice\\Documents\\xwechat_files\\...\\message_0.db","result":"success","sensitive":true}
{"timestamp":"2026-05-28T10:15:24+08:00","event":"process_scan_started","severity":"warning","operation":"scan_process_memory","target":"Weixin.exe","result":"success","sensitive":true}
{"timestamp":"2026-05-28T10:15:31+08:00","event":"database_decrypted","severity":"warning","operation":"decrypt_database","target":"message_0.db","output":"build\\verify_output\\message_0.db.sqlite","result":"success","bytes":6656000,"sensitive":true}
{"timestamp":"2026-05-28T10:15:37+08:00","event":"media_download_failed","severity":"warning","operation":"download_media","target":"https://shmmsns.qpic.cn/...","result":"failed","reason":"HTTP 400","sensitive":false}
```

JSON Lines 的优点是：

```text
1. 追加写入简单。
2. 出错时不容易损坏整份日志。
3. 可以用 PowerShell、jq、Python、SIEM 直接分析。
4. 适合记录批量导出中的逐项结果。
```

### C++ 审计日志示例

下面是一个防护侧审计日志的最小实现。它只负责记录事件，不做隐藏、不做规避、不改变目标应用状态。

```cpp
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>

class security_audit_log {
public:
  explicit security_audit_log(std::filesystem::path path) : path_(std::move(path)) {}

  void write(std::string_view event,
             std::string_view severity,
             std::string_view operation,
             std::string_view target,
             std::string_view result,
             std::string_view reason = {},
             std::string_view output = {},
             std::uintmax_t bytes = 0,
             bool sensitive = false) const {
    std::ofstream log(path_, std::ios::app);
    if (!log) {
      return;
    }

    log << "{\"timestamp\":\"" << json_escape(timestamp()) << '"'
        << ",\"event\":\"" << json_escape(event) << '"'
        << ",\"severity\":\"" << json_escape(severity) << '"'
        << ",\"operation\":\"" << json_escape(operation) << '"'
        << ",\"target\":\"" << json_escape(target) << '"'
        << ",\"result\":\"" << json_escape(result) << '"'
        << ",\"reason\":\"" << json_escape(reason) << '"'
        << ",\"output\":\"" << json_escape(output) << '"'
        << ",\"bytes\":" << bytes
        << ",\"sensitive\":" << (sensitive ? "true" : "false")
        << "}\n";
  }

private:
  static std::string timestamp() {
    const auto now = std::chrono::system_clock::now();
    const auto time = std::chrono::system_clock::to_time_t(now);
    std::tm local_time{};
#ifdef _WIN32
    localtime_s(&local_time, &time);
#else
    localtime_r(&time, &local_time);
#endif
    std::ostringstream output;
    output << std::put_time(&local_time, "%Y-%m-%dT%H:%M:%S%z");
    return output.str();
  }

  static std::string json_escape(std::string_view value) {
    std::string output;
    output.reserve(value.size());
    for (const char ch : value) {
      switch (ch) {
        case '\\':
          output += "\\\\";
          break;
        case '"':
          output += "\\\"";
          break;
        case '\n':
          output += "\\n";
          break;
        case '\r':
          output += "\\r";
          break;
        case '\t':
          output += "\\t";
          break;
        default:
          output.push_back(ch);
          break;
      }
    }
    return output;
  }

  std::filesystem::path path_;
};
```

使用方式：

```cpp
security_audit_log audit("build/security_audit.jsonl");

audit.write("database_discovered",
            "info",
            "discover_database",
            "C:\\Users\\Alice\\Documents\\xwechat_files\\...\\message_0.db",
            "success",
            "",
            "",
            0,
            true);

audit.write("process_scan_started",
            "warning",
            "scan_process_memory",
            "Weixin.exe",
            "success",
            "",
            "",
            0,
            true);

audit.write("database_decrypted",
            "warning",
            "decrypt_database",
            "message_0.db",
            "success",
            "",
            "build\\verify_output\\message_0.db.sqlite",
            6656000,
            true);
```

设计注意：

```text
1. 审计失败不应该导致主流程崩溃，但应该尽量暴露日志不可写问题。
2. 日志路径应由用户指定或明确展示。
3. 不要把 raw key、完整聊天正文、完整 token 写进审计日志。
4. 对路径、URL 可以记录必要信息；如涉及隐私，可增加脱敏模式。
```

### dry-run 设计

`dry-run` 的目标是在真正读取、解密、导出前，让用户看到将要发生什么。

建议输出：

```text
plan:
  discover_databases:
    - C:\Users\Alice\Documents\xwechat_files\...\message_0.db
    - C:\Users\Alice\Documents\xwechat_files\...\contact.db

  will_open_processes:
    - Weixin.exe
    - WeChat.exe

  will_read_files:
    - message_0.db
    - message_0.db-wal
    - contact.db

  will_write_outputs:
    - build\verify_output\message_0.db.sqlite
    - build\verify_output\contact.db.sqlite
    - build\verify_output\messages.jsonl

  sensitive_operations:
    - scan_process_memory
    - decrypt_database
    - export_plaintext_messages
```

命令行可以设计成：

```powershell
.\verify_dbs.exe --dry-run
.\export_messages.exe message_0.db.sqlite 100 --audit-log build\audit.jsonl --dry-run
.\download_moment_media.exe sns.db.sqlite build\moment_media 20 --thumbs --dry-run
```

dry-run 不应该：

```text
1. 打开目标进程。
2. 读取目标进程内存。
3. 解密数据库。
4. 下载媒体。
5. 生成明文导出文件。
```

dry-run 可以：

```text
1. 展示将访问的路径。
2. 展示将生成的输出。
3. 展示敏感操作类型。
4. 展示建议的清理命令。
5. 提示是否需要管理员权限或目标进程正在运行。
```

### snapshot-first 设计

`snapshot-first` 的目标是降低对 live DB 的干扰。它不是隐藏访问机制，而是减少对正在运行应用的影响，方便审计和回放。

推荐流程：

```text
1. 在输出目录创建 snapshot 子目录。
2. 只读打开源数据库。
3. 复制主 DB、WAL、SHM。
4. 记录源路径、快照路径、文件大小、修改时间。
5. 后续解密和解析只使用快照。
6. 导出结束后在审计日志中记录快照清理建议。
```

示例审计事件：

```jsonl
{"event":"snapshot_created","operation":"snapshot_database","target":"message_0.db","output":"build\\snapshot\\message_0.db","result":"success","bytes":6656000,"sensitive":true}
{"event":"snapshot_created","operation":"snapshot_database","target":"message_0.db-wal","output":"build\\snapshot\\message_0.db-wal","result":"success","bytes":238992,"sensitive":true}
```

工程注意：

```text
1. 快照复制失败要明确报错。
2. 不能静默回退到直接改原库。
3. WAL 和主库要尽量成组复制。
4. 快照目录要避免与最终导出目录混淆。
5. 快照可能包含敏感数据，必须在文档中提示清理。
```

### explain-risk 设计

`explain-risk` 用于告诉用户本次操作会触发哪些敏感行为。

示例输出：

```text
This operation may perform sensitive local actions:

[warning] scan_process_memory
  Opens Weixin.exe/WeChat.exe for read-only memory scanning.
  Purpose: find candidate database keys.
  Mitigation: no process injection, no memory write, no key persistence.

[warning] decrypt_database
  Reads encrypted DB and writes plaintext SQLite to output directory.
  Purpose: offline export.
  Mitigation: original DB is not modified; output path is explicit.

[info] media_download
  Downloads SNS media URLs from qpic.cn.
  Purpose: recover visible media attachments.
  Mitigation: each URL is logged; failures are per item.
```

这类输出可以降低误解，也能帮助用户评估风险。

### Sysmon 观察配置示例

Sysmon 可以帮助防守方观察敏感进程访问和文件创建。下面配置用于学习和实验，实际部署需要结合环境调优，避免过多误报。

```xml
<Sysmon schemaversion="4.90">
  <EventFiltering>
    <ProcessAccess onmatch="include">
      <TargetImage condition="contains">Weixin.exe</TargetImage>
    </ProcessAccess>

    <ProcessAccess onmatch="include">
      <TargetImage condition="contains">WeChat.exe</TargetImage>
    </ProcessAccess>

    <FileCreate onmatch="include">
      <TargetFilename condition="contains">\db_storage\</TargetFilename>
    </FileCreate>

    <FileCreate onmatch="include">
      <TargetFilename condition="contains">\verify_output\</TargetFilename>
    </FileCreate>

    <NetworkConnect onmatch="include">
      <DestinationHostname condition="contains">qpic.cn</DestinationHostname>
    </NetworkConnect>
  </EventFiltering>
</Sysmon>
```

观察重点：

```text
1. 哪个进程打开了 Weixin.exe / WeChat.exe。
2. 是否有短时间大量文件创建。
3. 是否生成了明文 sqlite、jsonl、图片或视频。
4. 是否访问了外部媒体 CDN。
5. 命令行参数是否包含敏感输入输出路径。
```

这类配置用于检测和审计，不用于阻断。要阻断需要结合企业安全产品、应用自保护或权限控制。

### 防守侧告警规则示例

一个比较稳妥的告警不应该只看一个事件，而应该看链路。

示例规则：

```text
规则名：
  local_sensitive_export_chain

条件：
  10 分钟内同一进程满足以下任意 3 项：
    1. 访问 xwechat_files 或 db_storage。
    2. 打开 Weixin.exe / WeChat.exe 进程句柄。
    3. 创建 .sqlite 输出文件。
    4. 创建 .jsonl 导出文件。
    5. 批量创建图片或视频文件。
    6. 访问 qpic.cn 媒体域名。

处置：
  记录审计日志，提示用户确认该导出是否授权。
```

告警分级建议：

```text
低：
  单次读取数据库路径，但没有解密输出。

中：
  读取数据库并生成明文 sqlite。

高：
  读取进程内存、解密数据库、批量导出明文内容同时发生。

严重：
  出现隐藏、注入、篡改、删除日志、异常提权等行为。
```

## 十、`ksana` 可实现的安全增强草案

下面是适合本项目后续实现的防守侧能力。

### audit-log

命令行：

```powershell
.\verify_dbs.exe --audit-log build\audit.jsonl
.\export_messages.exe message_0.db.sqlite 100 --audit-log build\audit.jsonl
.\download_moment_media.exe sns.db.sqlite build\moment_media 20 --audit-log build\audit.jsonl
```

记录内容：

```text
1. 输入数据库路径。
2. 输出文件路径。
3. 是否读取进程内存。
4. 是否合并 WAL。
5. quick_check 结果。
6. 导出条数。
7. 媒体下载成功、跳过、失败数量。
8. 失败原因。
```

不记录内容：

```text
1. raw key。
2. 完整聊天正文。
3. 完整联系人列表。
4. 完整媒体 token。
```

### dry-run

命令行：

```powershell
.\verify_dbs.exe --dry-run
.\print_moments.exe --dry-run
```

输出内容：

```text
1. 将扫描哪些默认目录。
2. 将尝试打开哪些进程。
3. 将读取哪些数据库。
4. 将写入哪些输出文件。
5. 哪些步骤属于敏感操作。
```

### snapshot-first

命令行：

```powershell
.\verify_dbs.exe --snapshot-first --snapshot-dir build\snapshot
```

行为：

```text
1. 先复制 DB/WAL/SHM。
2. 后续解密使用快照。
3. 审计日志记录快照来源和输出。
4. 结束时提示清理快照。
```

### explain-risk

命令行：

```powershell
.\verify_dbs.exe --explain-risk
```

输出：

```text
1. 本次操作为什么需要读取进程内存。
2. 为什么会生成明文 sqlite。
3. 输出目录在哪里。
4. 如何清理输出。
5. 项目不会执行哪些隐藏或篡改行为。
```

### cleanup-report

命令行：

```powershell
.\verify_dbs.exe --cleanup-report build\cleanup.md
```

输出：

```text
1. 本次生成的 sqlite。
2. 本次生成的 jsonl。
3. 本次下载的媒体文件。
4. 本次生成的快照。
5. 建议清理命令。
```

## 十一、安全研究中的问题拆解方式

做安全研究时，可以用下面的问题框架分析一个功能是否合理。

```text
1. 这个功能需要访问什么数据？
2. 这些数据是否属于当前用户？
3. 是否有更低侵入的方式？
4. 是否会修改目标应用状态？
5. 是否会产生明文敏感输出？
6. 用户是否知道输出在哪里？
7. 是否能审计每一步？
8. 是否可以失败得安全？
9. 是否有清理路径？
10. 是否涉及隐藏、伪装或绕过？
```

如果一个功能必须依赖隐藏、伪装或绕过才能成立，就不适合放进本项目。

## 十二、防守学习关键词

下面是适合继续学习的防守型关键词：

```text
Windows Event Tracing
Sysmon
ETW
EDR telemetry
File system minifilter
Process access auditing
Windows object manager
Handle access rights
Least privilege
Digital forensics
Chain of custody
Data loss prevention
Behavioral detection
Baseline anomaly detection
```

学习这些内容时，建议优先从“如何检测和审计”入手，而不是从“如何绕过”入手。

## 十三、和 `ksana` 的实践关系

`ksana` 适合继续增强这些方向：

```text
1. 增加导出审计日志。
2. 增加 dry-run，提前列出会读取哪些数据库和输出哪些文件。
3. 增加清理命令或清理报告。
4. 增加敏感输出提示。
5. 增加只读快照流程。
6. 增加 key 不落盘的明确保证。
7. 增加失败原因分类。
```

不适合增强这些方向：

```text
1. 隐藏进程。
2. 绕过目标软件监控。
3. 绕过安全产品。
4. 注入目标进程。
5. 篡改目标软件行为。
6. 删除或伪造审计记录。
```

### 已实现的低侵入策略

当前 `verify_dbs` 示例已经把“减少被误判”和“保持可审计”落到工程接口上。这里的目标不是隐藏行为，
而是减少不必要的敏感操作，并把必要操作解释清楚。

已支持：

```text
dry-run:
  只展示会读取哪些数据库、会写入哪些输出文件，不扫描进程、不解密、不写明文 sqlite。

explain-risk:
  在执行前说明为什么可能需要读取进程内存、输出目录在哪里、不会修改源数据库。

audit-log:
  用 JSONL 记录数据库选择、key cache 使用、是否触发进程内存扫描、解密输出等事件。
  每行包含 schema_version、tool、run_id、timestamp_epoch、operation、target、result 等字段。
  审计日志不记录 raw key、聊天正文或 token。

key-cache:
  显式 opt-in 的敏感缓存。按数据库 salt 保存已验证 key。
  后续运行先读取数据库 salt 并重新验证缓存 key，验证通过才使用。
  写入时带 metadata；Windows 下新 cache entry 使用当前用户 DPAPI 保护。
  旧版明文 cache 仍可读取，非 Windows 平台保留明文格式并在文件头标注 plaintext。

no-scan:
  强制只使用 key cache。缓存缺失或验证失败时直接失败，不再退回进程内存扫描。

snapshot-first:
  先复制 DB/WAL/SHM 到工作目录，再对快照离线处理，减少对 live DB 的反复读取。

cleanup-report:
  记录本次生成的 snapshot、明文 sqlite、key cache 等敏感文件，方便人工清理。
  每个产物带 level，例如 key cache / 明文 sqlite 为 critical，snapshot DB/WAL 为 medium-high/high。

plan-json:
  输出机器可读执行计划，方便 GUI、自动化和人工确认。

require-confirm:
  真实执行前要求显式 --confirm。未确认时只生成计划/审计并退出；没有 plan-json 时打印 stdout 计划。
  不创建 snapshot、不扫内存、不解密。

path guard:
  默认拒绝把输出、snapshot、key cache、plan、cleanup report 写回源 DB 目录。

scope limit:
  通过 --db-name / --max-dbs 缩小本次读取范围。

copy backpressure:
  通过固定 --copy-delay-ms 或按 MiB/s 的 --copy-rate-limit-mib 控制 snapshot 复制节奏，降低 I/O 峰值。

output-dir:
  明确指定明文 sqlite 输出目录，避免散落到不可预期位置。
```

这类设计可以降低误判风险的原因：

```text
1. 重复运行时，cache 命中后不再打开微信进程做内存扫描。
2. 每次使用 cache 前都会重新验证目标 DB salt 和 HMAC，不盲信旧 key。
3. 敏感行为变成显式参数，而不是隐式自动发生。
4. 审计日志能解释“为什么访问、访问了什么、输出到哪里”。
5. dry-run 可以先让用户和安全策略看到计划，而不是直接执行。
6. snapshot-first 把后续验证和解密转为离线处理，减少 live DB 访问次数。
7. 路径保护避免把明文 sqlite 或 key cache 写回应用数据目录。
8. 范围过滤和固定背压减少不必要读取和突发 I/O。
```

key 是否每次都不同：

```text
同一个数据库在没有重建、迁移、清库或 rekey 的情况下，salt/key 通常稳定。
不同数据库不应假设共用同一个 key。
因此 key cache 按数据库 salt 建索引，并且每次使用前都要对目标数据库重新验证。
```

推荐使用方式：

```powershell
# 第一次显式建立敏感缓存，并记录审计
.\verify_dbs.exe --key-cache build\ksana_key_cache.txt --save-key-cache --audit-log build\verify_audit.jsonl

# 后续运行只使用已验证缓存；缓存不覆盖时失败，不读取进程内存
.\verify_dbs.exe --key-cache build\ksana_key_cache.txt --no-scan --audit-log build\verify_audit.jsonl

# 执行前先查看计划和风险说明
.\verify_dbs.exe --dry-run --explain-risk

# 先快照再离线处理，并记录清理清单
.\verify_dbs.exe --snapshot-first --snapshot-dir build\verify_snapshot --cleanup-report build\verify_cleanup.md

# 输出机器可读计划；只处理指定 DB
.\verify_dbs.exe --dry-run --plan-json build\verify_plan.json --db-name sns.db --max-dbs 1

# 显式清理 key cache
.\verify_dbs.exe --key-cache build\ksana_key_cache.txt --clear-key-cache
```

不做的事情：

```text
1. 不隐藏进程、窗口、模块或文件访问。
2. 不绕过 EDR、杀毒、目标软件自保护或系统审计。
3. 不伪造、删除或篡改审计记录。
4. 不注入目标进程，不修改目标进程状态。
5. 不把 key cache 默认落盘；只有显式 --save-key-cache 才写入。
6. 不使用随机延迟、身份伪装或链路拆分来破坏安全产品关联。
```

一句话总结：

```text
安全研究可以理解检测对抗的原理，但工程实现应该选择透明、只读、可审计的路线。
```
