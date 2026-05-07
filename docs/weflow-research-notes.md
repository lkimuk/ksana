# WeFlow 研究笔记学习摘要

本文整理自 WeFlow 文档站的 24 篇研究文章：

```text
https://doc.weflow.top/
```

站点内容当前打包在前端资源中：

```text
https://doc.weflow.top/assets/index-CuoIFGQ5.js
```

整理目标不是复刻原文，而是把对 `ksana` 有价值的结构、算法和实现路线沉淀下来，作为后续开发参考。

## 文章总览

```text
00-一切的起点
01-微信文件存储分析
01-01-Message表细节
01-02-Session表细节
01-03-Contact表细节
01-04-Sns朋友圈表细节
01-05-FTS消息搜索表细节
01-06-表情表细节
01-07-多媒体表细节
01-08-硬链接表细节
01-09-头像表细节
02-核心解析机制
02-01-图片DAT文件解密算法
02-02-朋友圈解析机制
02-03-朋友圈媒体下载
02-04-语音解密机制
02-05-商店表情解析与无URL处理机制
03-密钥获取机制总览
03-01-Windows密钥获取实现
03-02-macOS密钥获取实现
03-03-Linux密钥获取实现
03-04-图片AES与XOR密钥获取机制
98-联系与支持
99-致谢与鸣谢
```

其中 `98` 和 `99` 是联系、支持与致谢类附录；技术实现重点集中在 `01`、`02`、`03` 三组。

## 一、数据库与目录结构

WeFlow 的第一组文章把微信本地数据拆成“目录模型 + 数据库表模型”两层。对 `ksana` 来说，当前已经实现了数据库发现、数据库 key 查找、SQLCipher 解密和部分图片资源定位，下一步可以在解密后的 SQLite 上增加结构化解析。

### 目录模型

微信数据不是一个单一数据库，而是按账号目录、数据库目录、附件目录、缓存目录拆散存储。需要先确定账号根目录，再把数据库和资源目录关联起来。

关键目录关系：

```text
账号根目录
  db / 各类加密数据库
  msg / attach / 图片、视频、文件等资源
  sns / 朋友圈资源和缓存
  avatar / 头像缓存
  kvcomm / 图片 key 推导所需 code 来源之一
```

对 `ksana` 的意义：

1. `database_discovery` 不应只返回数据库路径，最好保留账号根目录、`wxid`、资源根目录、`kvcomm` 目录等上下文。
2. 图片恢复不应只依赖 `message_resource.db`，后续要能结合 `hardlink.db`、`msg/attach` 和文件名规则做兜底。
3. 多账号场景下，`wxid` 和数据库目录必须绑定，避免拿错账号导致图片 AES key 推导失败。

### 主要数据库

WeFlow 将数据库分成以下几类：

```text
message_*.db       聊天消息分片
session.db         会话、未读、会话删除状态
contact.db         联系人、群、企业号、OpenIM 等资料
sns.db             朋友圈时间线、草稿、发布任务、互动数据
message_fts.db     消息全文检索索引
emoticon.db        表情包、自定义表情、商店表情资料
media_*.db         语音等媒体记录
hardlink.db        图片、视频、文件与真实资源路径映射
head_image.db      头像资料
```

对 `ksana` 的意义：

1. 当前核心是“解密”，下一阶段可以增加 `reader` 或 `parser` 层，把解密输出转成稳定的 C++ 数据结构。
2. `message_fts.db` 可能包含微信自定义 tokenizer。普通 `sqlite3 integrity_check` 报错不一定代表解密失败。
3. `hardlink.db` 是资源恢复的重要补充，不应只把它当作普通数据库。

## 二、消息与会话解析

`message_*.db` 是聊天内容核心。WeFlow 将它拆成消息表、名字映射表、时间戳表、发送信息、删除信息、历史消息等多组表。

### Message 表要点

需要重点关注：

```text
Msg_*                    消息主体
Name2Id                  用户名、群名与内部 id 映射
TimeStamp                时间辅助信息
SendInfo                 发送状态
DeleteInfo               删除记录
DeleteResInfo            资源删除记录
HistoryAddMsgInfo        历史增量消息
HistorySysMsgInfo        历史系统消息
compression_record       WCDB 压缩记录
```

实现建议：

1. 先建立统一消息模型，只抽取稳定字段：消息 id、会话 id、发送者、接收者、时间、消息类型、子类型、正文、资源引用。
2. `Name2Id` 应作为基础索引加载，后续解析 `Msg_*` 时使用。
3. 对压缩、XML、protobuf 或二进制字段不要提前强解析；先保留 raw 字段，按类型逐步补 parser。

### Session 表要点

`session.db` 描述会话列表、未读状态、删除状态和非联系人会话信息。

重要表：

```text
SessionTable
SessionUnreadListTable_1
SessionUnreadStatTable_1
SessionDeleteTable
SessionNoContactInfoTable
Name2Id
```

实现建议：

1. 会话解析应独立于消息解析，生成 `Conversation` 模型。
2. 未读数、最后消息、置顶、免打扰、删除状态等字段要和 UI 状态分开建模。
3. 会话被删除不代表消息数据库里一定没有记录。

## 三、联系人、群与头像

`contact.db` 信息量最大，覆盖个人联系人、陌生人、群、群成员、企业号、OpenIM、标签、ticket、操作日志等。

关键表：

```text
contact
stranger
chat_room
chatroom_member
name2id
encrypt_name2id
contact_label
ticket_info
biz_info
biz_profile
openim_*
chat_room_info_detail
oplog
```

实现建议：

1. 联系人模型应区分 `User`、`Room`、`RoomMember`、`Label`、`BizAccount`。
2. 群成员资料不要只依赖 `contact`，需要结合 `chat_room` 和 `chatroom_member`。
3. `head_image.db` 可作为头像解析入口，头像缓存文件应作为资源层处理。

## 四、朋友圈解析

朋友圈由 `sns.db` 和媒体缓存共同组成。WeFlow 把它拆成时间线记录、广告时间线、临时消息、草稿、发布任务、置顶、断点、错误消息和语音等。

关键表：

```text
SnsTimeLine
SnsAdTimeLine
SnsMessage_tmp3
SnsDraft
SnsPublishTask
SnsTopItem_1
SnsMainTimeLineBreakFlag
SnsUserTimeLineBreakFlagV2
SnsErrorMessage
SnsNoteVoice
```

解析思路：

1. 最小输入是朋友圈原始记录。
2. 可从 `tid` 推导时间。
3. 单条朋友圈可以提取正文、作者、媒体、链接、点赞、评论等。
4. 媒体 URL 需要归一化。
5. LivePhoto 要单独处理图片与视频组合。
6. 评论和点赞要建立独立互动模型。

对 `ksana` 的意义：

1. 朋友圈解析可以作为数据库解密后的第二阶段功能。
2. 媒体下载与解密要与聊天图片 DAT 解密分开，因为来源、URL、缓存策略不同。
3. 去重规则很重要，同一媒体可能有多个 URL 或缓存副本。

## 五、图片 DAT 解密

WeFlow 对聊天图片 DAT 解密的结论非常适合补强当前 `ksana` 的图片恢复模块。

### 版本判断

解密前必须先判断 DAT 版本。不同版本算法不同，不能混用。

大体分为：

```text
V3       全文件 XOR
V1/V2    分段解密
```

V1/V2 重点在数据布局：文件前部有 AES 段，尾部有 XOR 段。应先按版本拆段，再分别处理。

### V1/V2 分段思路

推荐抽象为：

```text
read dat
detect version
split encrypted aes segment and xor tail
decrypt aes segment
xor tail
merge output
detect output format
```

输出格式不能只看扩展名，应通过文件头识别：

```text
JPG
PNG
WEBP
GIF
WXGF
```

`wxgf` 是特殊情况：解密后仍可能不是普通图片，需要继续做格式处理或转换。

### 对当前代码的影响

当前 `image_decryptor` 已经实现了图片解密的主体逻辑。后续应检查：

1. 版本检测是否足够明确。
2. AES 段和 XOR 尾段是否严格按版本拆分。
3. 输出格式识别是否包含 `wxgf`。
4. 是否把“密钥获取失败”和“密钥正确但格式后处理失败”区分开。

## 六、图片 AES/XOR 密钥获取

这是本次学习里对 `ksana` 最直接有用的部分。

### 两个密钥

图片 DAT 解密不只需要一个 key，而是需要：

```text
xorKey
aesKey
```

数据库密钥和图片密钥不是同一类东西，不能混用。

### 推荐主流程

WeFlow 推荐优先走本地推导：

```text
kvcomm -> code -> wxid 清洗 -> 计算 xorKey/aesKey -> 样本验真
```

公式：

```text
xorKey = code & 0xFF
aesKey = MD5(String(code) + cleanedWxid).substring(0, 16)
```

其中：

1. `code` 来自 `kvcomm` 目录中的文件名。
2. `cleanedWxid` 需要从账号目录或账号信息中提取并清洗。
3. 算出的 key 必须用真实 V2 样本验真。

### 验真方式

推荐验真逻辑：

```text
read V2 dat sample
take encrypted bytes from known header segment
AES-128-ECB decrypt with candidate aesKey
check image magic header
```

命中以下头部之一才算成功：

```text
JPG / PNG / WEBP / WXGF / GIF
```

### 无 code 兜底

如果拿不到 `code`：

1. 可从 V2 样本末尾两字节估算 `xorKey`。
2. 再对微信进程做内存扫描，寻找可用 `aesKey`。
3. 每个候选都必须用样本头验真。

对 `ksana` 的意义：

1. 当前 `image_key_finder` 以进程扫描为主，但真实验证中 V2 key 扫描不稳定。
2. 应新增 `kvcomm` 推导路径作为主路径。
3. 内存扫描保留为 fallback，而不是首选。
4. `database_discovery` 应输出 `wxid` 和 `kvcomm` 路径，供图片 key 查找使用。

## 七、语音、表情和多媒体

### 语音

语音记录需要跨库定位。大体链路：

```text
Msg_* message -> voice key fields -> media_*.db VoiceInfo -> raw voice data -> playable audio
```

实现建议：

1. 消息解析时保留语音消息的关键字段。
2. `media_*.db` 需要建立 `VoiceInfo` 查询接口。
3. 输出阶段再做格式判断和转码，不要在读取阶段硬编码。

### 表情

商店表情和自定义表情需要多层兜底：

```text
message fields -> md5/url -> emoticon.db -> local cache
```

如果消息里没有 URL，可以通过 `emoticon.db` 或本地缓存回填。

实现建议：

1. 表情资源模型应以 `md5` 为核心索引。
2. URL 缺失不是失败，应进入本地缓存兜底。
3. 商店表情、收藏表情、自定义表情最好分类型处理。

### 多媒体和 hardlink

`hardlink.db` 是图片、视频、文件定位的重要数据库。

实现建议：

1. 图片恢复可以优先用消息资源表，再用 `hardlink.db` 补映射。
2. 视频和文件恢复需要单独模型，不要硬塞进图片恢复流程。
3. checkpoint 表可用于判断资源是否完整、是否已迁移或删除。

## 八、消息类型判定

WeFlow 的“扩展消息类型”文章强调两层判型：

```text
local_type      一级类型
appmsg/type     二级类型
```

推荐流程：

1. 先看 `local_type`。
2. 如果是 appmsg 类，再解析 XML 或二进制字段里的 `type`。
3. 对媒体、转账、红包、引用、文件、小程序等做二级分类。
4. 对无法识别的类型保留 raw 数据和原始类型值。

实现建议：

1. `ksana` 后续若做导出，应先提供稳定的消息类型枚举。
2. 不认识的类型不能丢弃，应标记为 `unknown` 并保留原始字段。
3. 统计 SQL 可作为验收工具，用于检查类型覆盖率。

## 九、数据库密钥获取

WeFlow 把数据库密钥获取按平台拆开。

### Windows

Windows 方案以字符串锚点和引用链为主：

```text
锁定模块与节区
以字符串为锚点
计算中间对象地址
二次引用追踪到目标函数
必要时整体镜像分块扫描
```

对当前 `ksana`：

1. 现有 Windows 内存扫描是可行基础。
2. 后续可增加版本特征和字符串锚点，以减少盲扫范围。
3. 扫描结果仍应经过数据库 page HMAC 验证。

### macOS

macOS 重点是 ARM64 语义形态扫描和严格收敛。受系统安全策略影响，进程扫描通常需要权限。

对当前 `ksana`：

1. 未来做跨平台时，不能照搬 Windows 内存读取。
2. 需要先设计平台抽象，再实现 Mach-O、进程权限和 ARM64 指令分析。

### Linux

Linux 方案是静态分析 ELF 节区，先定位 `targetVA`，再映射到进程绝对地址。

核心链路：

```text
解析 ELF 节区
字符串锚点
第一跳引用
反推出中间目标
第二跳引用
回溯函数头
targetVA -> targetAddr
```

对当前 `ksana`：

1. 如果要支持 Linux，应新增 ELF 分析模块，而不是只做 `/proc/pid/mem` 扫描。
2. 权限模型要单独处理，很多环境需要更高权限读取进程内存。

## 十、建议落地路线

### 第一优先级：图片 key 推导

新增基于 `kvcomm` 的图片 AES/XOR key 推导：

```text
discover account root
discover kvcomm
extract code candidates
clean wxid
derive xorKey/aesKey
validate against V2 dat sample
```

建议模块：

```text
include/ksana/core/image_key_deriver.h
src/core/image_key_deriver.cpp
```

或者合并进现有：

```text
image_key_finder.h / image_key_finder.cpp
```

但需要区分：

```text
derive from kvcomm
scan from process memory
validate candidate
```

### 第二优先级：资源定位增强

把图片恢复输入从单一 `message_resource.db` 扩展为：

```text
message_resource.db
hardlink.db
msg/attach
known dat samples
```

目标是减少“数据库中有记录但找不到本地文件”的情况。

### 第三优先级：解密后结构化读取

建立最小 SQLite 读取层：

```text
Conversation
Message
Contact
Room
MediaResource
EmojiResource
```

这部分可以先做只读工具，不急着放入核心 API。

### 第四优先级：验收工具

增加几个命令行示例：

```text
inspect_account
derive_image_keys
verify_dat_sample
export_messages
inspect_hardlink
```

其中 `derive_image_keys` 和 `verify_dat_sample` 最适合先做，因为能直接解决当前 V2 图片 key 获取问题。

## 十一、当前项目差距

当前 `ksana` 已有：

```text
数据库发现
数据库 key 内存扫描
SQLCipher 4 page 校验与解密
图片资源读取
图片 DAT 解密主体
图片 V2 key 内存扫描尝试
```

相对 WeFlow 文档，主要缺口是：

```text
kvcomm code 提取
wxid 清洗与账号绑定
图片 key 公式推导
V2 样本验真闭环
hardlink.db 辅助资源定位
解密后 SQLite 结构化解析
消息、联系人、朋友圈、表情、语音 parser
跨平台数据库 key 定位策略
```

短期最值得补的是：

```text
kvcomm -> code -> wxid -> aesKey/xorKey -> sample validation
```

这条路线成本低，且能直接替代当前不稳定的 V2 图片 key 进程扫描。

