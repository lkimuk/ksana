# Core 解密说明

`core` 是当前项目里的微信数据库解密核心，负责三件事：

```text
找 key -> 验 key -> 解 db
```

当前实现面向 Windows 微信 4.x 本地数据库，数据库格式按 SQLCipher 4 处理。

## 目录结构

```text
include/ksana/core/
  database_discovery.h
  key.hpp
  key_finder.h
  key_validator.h
  decryptor.h

src/core/
  database_discovery.cpp
  key_finder.cpp
  key_validator.cpp
  decryptor.cpp
  database.h
  database.cpp

src/platform/
  process_memory.h

src/platform/windows/
  process_memory_windows.cpp
```

## 文件职责

```text
database_discovery.h / database_discovery.cpp
```

自动发现微信数据库路径，按账号和存储目录分组。

```text
key.hpp
```

定义强类型 key、salt、候选 key 结构，以及 hex 和 binary 的转换。

```text
key_finder.h / key_finder.cpp
```

扫描微信进程内存，提取候选 key。

```text
key_validator.h / key_validator.cpp
```

读取数据库 page 1，用 HMAC 校验 key 是否属于这个数据库。

```text
decryptor.h / decryptor.cpp
```

逐页解密 SQLCipher 数据库，输出普通 SQLite 数据库。

```text
database.h / database.cpp
```

内部 SQLCipher 4 实现，包括 page 读取、salt 提取、HMAC 校验、AES-CBC 解密。

```text
process_memory.h / process_memory_windows.cpp
```

平台层。Windows 下负责枚举进程、枚举内存区域、读取进程内存。

## 解密原理

微信 4.x 的本地 `.db` 不是普通 SQLite，而是 SQLCipher 加密数据库。

核心参数：

```text
page size: 4096
reserve size: 80
salt size: 16
iv size: 16
hmac size: 64
cipher: AES-256-CBC
hmac: HMAC-SHA512
pbkdf2: PBKDF2-HMAC-SHA512
```

每个数据库 page 大致结构：

```text
page 1:
  [16 bytes salt]
  [encrypted page payload]
  [16 bytes iv]
  [64 bytes hmac]

page 2+:
  [encrypted page payload]
  [16 bytes iv]
  [64 bytes hmac]
```

page 1 解密后需要补回 SQLite 文件头：

```text
SQLite format 3\0
```

## 找 Key

微信运行时，数据库 raw key 会出现在微信进程内存中。

当前扫描这些进程：

```text
Weixin.exe
WeChat.exe
WeChatAppEx.exe
```

扫描内存时匹配这种文本模式：

```text
x'<64 hex key><32 hex salt>'
```

含义：

```text
64 hex key  = 32 bytes raw key
32 hex salt = 16 bytes database salt
```

扫描结果会生成 `key_candidate`：

```cpp
struct key_candidate {
  key_type enc_key;
  salt_type salt;
  std::uint32_t process_id;
  std::uintptr_t address;
};
```

注意：同一个 key 可能在进程内存里出现多次，所以候选数量通常大于实际 key 数量。

## 验 Key

只靠内存扫描不能直接证明 key 可用，所以需要用数据库 page 1 HMAC 验证。

流程：

```text
1. 读取数据库 page 1
2. 取 page 1 前 16 bytes 作为 salt
3. 用 raw key 和 salt 派生 HMAC key
4. 重新计算 page 1 HMAC
5. 对比数据库 page 1 末尾保存的 HMAC
```

HMAC key 派生规则：

```text
mac_salt = salt 每个 byte xor 0x3a
mac_key  = PBKDF2-HMAC-SHA512(raw_key, mac_salt, iterations=2, output=32 bytes)
```

page HMAC 输入：

```text
page 1:
  page[16 : page_size - reserve_size + iv_size]
  little-endian page number

page 2+:
  page[0 : page_size - reserve_size + iv_size]
  little-endian page number
```

这里 page number 使用 little-endian。实测微信数据库按 little-endian 校验。

## 解 DB

通过 HMAC 验证后，按 page 逐页解密。

流程：

```text
1. 读取 encrypted db 文件大小
2. 按 4096 bytes 切 page
3. 对每个 page 取 IV
4. 用 raw key 执行 AES-256-CBC 解密
5. page 1 补回 SQLite header
6. 写出普通 SQLite db
```

page 1：

```text
encrypted = page[16 : page_size - reserve_size]
iv        = page[page_size - reserve_size : page_size - reserve_size + 16]
output    = "SQLite format 3\0" + decrypted_payload
```

page 2+：

```text
encrypted = page[0 : page_size - reserve_size]
iv        = page[page_size - reserve_size : page_size - reserve_size + 16]
output    = decrypted_payload
```

## 对外 API

统一入口：

```cpp
#include <ksana/ksana.h>
```

自动发现微信数据库：

```cpp
auto groups = ksana::core::discover_databases();
auto message_dbs = ksana::core::discover_message_databases();
```

默认扫描：

```text
%USERPROFILE%\xwechat_files
%USERPROFILE%\Documents\xwechat_files
```

也可以指定根目录：

```cpp
auto groups = ksana::core::discover_databases("C:\\Users\\Alice\\Documents\\xwechat_files");
```

找所有候选 key：

```cpp
auto candidates = ksana::core::find_keys();
```

按数据库验证 key：

```cpp
std::vector<std::filesystem::path> db_paths = {
  "message_0.db",
};

auto candidates = ksana::core::find_keys_for_databases(db_paths);
```

单独验 key：

```cpp
bool ok = ksana::core::validate_key("message_0.db", candidates.front());
```

解密数据库：

```cpp
ksana::core::decrypt_database("message_0.db", "message_0.db.sqlite", candidates.front());
```

解密并离线合并旁路 WAL：

```cpp
auto wal = ksana::core::decrypt_database_with_wal(
  "message_0.db", "message_0.db.sqlite", candidates.front());
```

`decrypt_database` 保持只解主库；`decrypt_database_with_wal` 会寻找同目录的
`<db>-wal`，校验 WAL header checksum、frame salt 和 rolling checksum 后，按
commit frame 分组把已提交 page 解密后回写到输出 sqlite。校验失败时会跳过 WAL，
合并后 `PRAGMA quick_check` 失败时会自动回退为只解主库。
返回值包含：

```text
wal_found
wal_applied
wal_skipped
wal_rolled_back
frames_applied
transactions_applied
```

## 测试工具

示例工具：

```text
examples/src/verify_dbs.cpp
```

用法：

```powershell
.\build\examples\Debug\verify_dbs.exe "C:\path\to\db_storage\message"
```

不传参数时，会自动发现当前用户的 message 数据库：

```powershell
.\build\examples\Debug\verify_dbs.exe
```

低侵入和可审计选项：

```powershell
.\build\examples\Debug\verify_dbs.exe --dry-run
.\build\examples\Debug\verify_dbs.exe --explain-risk
.\build\examples\Debug\verify_dbs.exe --audit-log build\verify_audit.jsonl
.\build\examples\Debug\verify_dbs.exe --key-cache build\ksana_key_cache.txt --save-key-cache
.\build\examples\Debug\verify_dbs.exe --key-cache build\ksana_key_cache.txt --no-scan
.\build\examples\Debug\verify_dbs.exe --key-cache build\ksana_key_cache.txt --clear-key-cache
.\build\examples\Debug\verify_dbs.exe --snapshot-first --snapshot-dir build\verify_snapshot
.\build\examples\Debug\verify_dbs.exe --cleanup-report build\verify_cleanup.md
.\build\examples\Debug\verify_dbs.exe --plan-json build\verify_plan.json --dry-run
.\build\examples\Debug\verify_dbs.exe --plan-json build\verify_plan.json --require-confirm
.\build\examples\Debug\verify_dbs.exe --plan-json build\verify_plan.json --require-confirm --confirm
.\build\examples\Debug\verify_dbs.exe --db-name sns.db --max-dbs 1
.\build\examples\Debug\verify_dbs.exe --copy-delay-ms 25
.\build\examples\Debug\verify_dbs.exe --copy-rate-limit-mib 8
.\build\examples\Debug\verify_dbs.exe --output-dir build\verify_output
```

`--key-cache` 是显式 opt-in。缓存按数据库 salt 保存已验证 key，可以在后续运行中先验证缓存，
缓存覆盖所有目标数据库时会跳过微信进程内存扫描，从而减少 `OpenProcess` /
`ReadProcessMemory` 类敏感行为。缓存文件本身属于敏感数据，默认不会创建；只有同时传入
`--save-key-cache` 才会写入。`--no-scan` 可强制只用缓存，缓存缺失或失效时直接失败。

同一个数据库在未重建或 rekey 的情况下，salt/key 通常稳定，可通过 cache 复用；不同数据库
不应假设共用同一个 key。缓存每次使用前都会重新按目标数据库验证，验证失败会丢弃该条缓存。
cache 文件写入时会带 metadata。Windows 下新写入的 cache entry 使用当前用户 DPAPI 保护，
旧版明文 cache 仍可读取；非 Windows 平台保留明文格式并标注 plaintext。`--clear-key-cache`
可显式删除缓存。
缓存读写和验证现在由 `ksana::core::key_cache_store`、`validate_cached_keys` 和
`database_paths_missing_cached_keys` 提供，CLI 只负责 opt-in、审计和流程编排；DPAPI 与缓存行格式细节
不暴露给示例入口。

`--snapshot-first` 会先把 `.db/.db-wal/.db-shm` 复制到 snapshot 目录，再对快照离线验证和解密，
减少对 live DB 的反复读取。`--cleanup-report` 会记录本次生成的 snapshot、明文 sqlite、key cache
等敏感文件，方便人工清理。`--audit-log` 输出 JSONL，每行带 `schema_version`、`tool`、`run_id`、
`timestamp_epoch`、`operation`、`target`、`result` 等字段，但不写 raw key、正文或 token。
snapshot 复制由 `ksana::core::make_database_snapshot_targets` 和 `create_database_snapshots`
提供，CLI 只负责把 snapshot 产物映射到 cleanup report 的敏感等级。
`--plan-json` 会在执行前输出机器可读计划，适合 GUI 或自动化确认。
`--require-confirm` 会在真实执行前要求显式 `--confirm`；未确认时会在生成 plan/audit 后退出。
如果没有设置 `--plan-json`，会把 dry-run 计划打印到 stdout；不会创建 snapshot、不扫描内存、不解密。
cleanup report 会给每个产物标注敏感等级，例如 key cache 和明文 sqlite 为 `critical`，
snapshot DB/WAL 为 `medium-high`/`high`，plan/audit 为 `medium`。

默认会拒绝把输出、snapshot、key cache、plan、cleanup report 写回源 DB 目录，避免把明文或 key
放回应用数据目录。确有需要时可显式传入 `--allow-unsafe-output`。

`--db-name`、`--max-dbs` 用于缩小本次读取范围；`--copy-delay-ms` 用于 snapshot 复制后做固定背压，
`--copy-rate-limit-mib` 用于按 MiB/s 控制 snapshot 复制速度，降低 I/O 峰值。它们是透明的低侵入
控制，不用于隐藏或伪装行为。

它会：

```text
1. 收集目录下的 .db 文件
2. 按 --db-name / --max-dbs 缩小范围
3. 校验输出路径不写回源 DB 目录
4. 如果设置 --snapshot-first，先复制 DB/WAL/SHM 到 snapshot 目录
5. 读取工作 DB 的 salt
6. 如果传入 key cache，先验证缓存 key
7. 只在缓存未覆盖目标数据库且未设置 --no-scan 时扫描微信进程内存
8. 验证候选 key
9. 解密验证成功的 db
10. 如果存在 <db>-wal，尝试离线 checkpoint 到输出 sqlite
11. 校验 WAL salt/checksum，通过后才合并 committed frames
12. WAL 合并后跑 PRAGMA quick_check；失败时自动回退为只解主库
13. 输出到 build/verify_output 或 --output-dir 指定目录
14. 如果设置 --cleanup-report，记录本次产生的敏感输出
```

## 实测结果

测试目录形态：

```text
%USERPROFILE%\Documents\xwechat_files\<wxid>\db_storage\message
```

解密成功的数据库：

```text
biz_message_0.db
media_0.db
message_0.db
message_fts.db
message_resource.db
```

输出文件：

```text
build/verify_output/biz_message_0.db.sqlite
build/verify_output/media_0.db.sqlite
build/verify_output/message_0.db.sqlite
build/verify_output/message_fts.db.sqlite
build/verify_output/message_resource.db.sqlite
```

SQLite 文件头均为：

```text
SQLite format 3
```

完整性检查：

```text
biz_message_0.db.sqlite        ok
media_0.db.sqlite              ok
message_0.db.sqlite            ok
message_resource.db.sqlite     ok
```

WAL 合并验证：

```text
message_0.db: wal frames 344, transactions 16, quick_check ok
contact.db: wal merge failed quick_check, verify_dbs 自动回退为只解主库
```

`message_fts.db.sqlite` 可以打开、列表、查询普通表数据，但 `PRAGMA integrity_check`
报 `SQL logic error`。原因是库里存在微信自定义 FTS tokenizer：

```text
MMFtsTokenizer disable_pinyin
```

普通 sqlite3 不包含这个 tokenizer，所以不能用常规 `integrity_check` 完整验证 FTS 虚表。

## Key 关系

这组数据库不是共用同一个 key。

实测每个数据库对应不同 key：

```text
biz_message_0.db        different key
media_0.db              different key
message_0.db            different key
message_fts.db          different key
message_resource.db     different key
```

也就是：

```text
一库一个 salt
一库一个 key
```

日志里看到多个 verified candidates，是因为同一个 key 在微信进程内存中可能出现多次。

## OpenSSL

当前密码学实现使用 OpenSSL：

```text
AES-256-CBC       EVP
HMAC-SHA512      EVP_Q_mac
PBKDF2-SHA512    PKCS5_PBKDF2_HMAC
```

CMake：

```cmake
find_package(OpenSSL REQUIRED)
target_link_libraries(ksana PUBLIC OpenSSL::Crypto)
```

Windows 下如果 CMake 找不到 OpenSSL：

```powershell
cmake -S . -B build -DOPENSSL_ROOT_DIR="D:\softwares\OpenSSL 3.5 LTS"
cmake --build build --config Debug
```

## 当前边界

已经实现：

```text
Windows 进程扫描
微信数据库路径自动发现
key candidate 提取
page 1 HMAC 验证
SQLCipher 4 page 解密
OpenSSL crypto backend
真实微信 message 目录验证
WAL 离线合并，带 salt/checksum 校验和 quick_check 回退
```

尚未实现：

```text
Linux 进程内存读取
macOS 进程内存读取
稳定去重后的批量解密 API
```

## 群聊消息导出

新增轻量消息模型、库级导出 API 和示例导出工具：

```text
include/ksana/core/message.h
include/ksana/core/message_exporter.h
src/core/message.cpp
src/core/message_exporter.cpp
examples/src/export_messages.cpp
examples/src/export_room_city_stats.cpp
```

当前目标是先把解密后的 `message_*.db.sqlite` 群聊主链路跑通，并保留 raw 字段，避免未知类型丢数据。
外部调用方可以直接使用 `ksana::core::export_chat_messages`，示例工具只负责 CLI 和 JSON Lines 输出。

库级 API：

```cpp
ksana::core::message_export_options options;
options.message_db_path = "message_0.db.sqlite";
options.contacts_db_path = "contact.db.sqlite";
options.head_images_db_path = "head_image.db.sqlite";
options.avatar_output_dir = "avatars";
options.self_username = "wxid_xxx";
options.limit_per_table = 100;
options.group_only = true;

auto messages = ksana::core::export_chat_messages(options);
```

群成员与城市分布 API：

```cpp
ksana::core::chat_room_member_export_options member_options;
member_options.contacts_db_path = "contact.db.sqlite";
member_options.room_display_name = "C++ Joie de Coding";

auto members = ksana::core::export_chat_room_members(member_options);
auto city_stats = ksana::core::summarize_chat_room_member_cities(member_options);

ksana::core::chat_room_member_city_stat_options stat_options;
stat_options.members = member_options;
stat_options.include_unknown_location = false;
auto known_city_stats = ksana::core::summarize_chat_room_member_cities(stat_options);
```

大批量导出可用流式接口，避免一次性保留所有消息：

```cpp
ksana::core::export_chat_messages(options, [](ksana::core::exported_chat_message message) {
  // consume message
});
```

用法：

```powershell
.\build_current\examples\Debug\export_messages.exe build\verify_output\message_0.db.sqlite 100 --group-only
.\build_current\examples\Debug\export_messages.exe build\verify_output\message_0.db.sqlite 100 --group-only --contacts build\verify_output\contact.db.sqlite
.\build_current\examples\Debug\export_messages.exe build\verify_output\message_0.db.sqlite 100 --group-only --contacts build\verify_output\contact.db.sqlite --self wxid_ebuffjjcrcmv21
.\build_current\examples\Debug\export_messages.exe build\verify_output\message_0.db.sqlite 100 --group-only --contacts build\verify_output\contact.db.sqlite --head-images build\verify_output\head_image.db.sqlite --avatar-output build\verify_output\avatars --self wxid_ebuffjjcrcmv21
.\build_current\examples\Debug\export_room_city_stats.exe build\verify_output\contact.db.sqlite --room-name "C++ Joie de Coding"
.\build_current\examples\Debug\export_room_city_stats.exe build\verify_output\contact.db.sqlite --room-name "C++ Joie de Coding" --known-only
```

已支持：

```text
扫描 Msg_* 表
通过 Name2Id.user_name 的 MD5 反推 Msg_<hash> 对应会话
通过 Name2Id.rowid + real_sender_id 解析群聊发送者
识别 @chatroom 群聊
输出 JSON Lines
文本消息去掉群聊 sender:\n 前缀
28 B5 2F FD 开头的 WCDB/zstd 内容自动解压
图片、视频、appmsg、位置、名片等 XML 内容可还原到 content
图片、视频、appmsg、位置、名片、引用、系统消息 XML 可输出结构化对象
appmsg 已覆盖子类型分类、action、low/data URL、appid、source display、附件文件名/扩展名/md5/大小等常见字段
appmsg 子类型可识别 link / file / sticker / record / note / mini_program / reference / pat / unknown
网页分享已覆盖 webview share original/open URL；小程序已覆盖 username/appid/pagepath/service type；拍一拍已覆盖双方 username、suffix 和 template
引用消息已覆盖来源用户名、显示名、原文、原消息类型、svrid 和 create time
系统消息已覆盖 sysmsg type、title/des，以及撤回消息 session/msgid/replacemsg
位置已覆盖 from_label / map_type；名片已覆盖 antispam ticket / encrypt username / openim appid
可选读取 contact.db.sqlite，补全群名、群成员资料、头像 URL 和成员归属校验
联系人资料已补充 province / city；优先读取显式列，真实 schema 中可从 contact.extra_buffer protobuf 字段回退解析
解析 chat_room.ext_buffer 中的 protobuf 成员记录，补充 sender_room_member / sender_room_display_name
支持按 room_username 或 room_display_name 枚举群成员，并输出群成员城市分布统计
可选读取 head_image.db.sqlite，导出本地头像文件并补充 conversation_local_avatar / sender_local_avatar
可选 --self <username> 修正当前账号发送的群消息 is_outgoing
所有消息保留 raw_content_hex / bytes_extra_hex
基础类型分类：text / image / voice / video / emoticon / app / file / location / contact / system / unknown
```

真实 `message_0.db.sqlite` 验证结果：

```text
limit-per-table: 100
group-only exported lines: 583
app: 86
contact: 12
emoticon: 40
image: 53
location: 4
system: 16
text: 363
video: 9
empty content: 0
image objects: 53
video objects: 9
app objects: 118
app kind link: 75
app kind reference: 26
app kind file: 10
app kind note: 6
app kind mini_program: 1
app kind record: 1
app kind sticker: 1
location objects: 4
contact objects: 12
reference objects: 26
system objects: 5
with --contacts:
conversation_display_name: 583
room objects: 583
sender_display_name: 567
sender_profile objects: 567
sender_is_room_member: 567
sender_is_room_member_true: 567
with --contacts --self wxid_ebuffjjcrcmv21:
outgoing: 70
sender_room_member objects: 567
sender_room_display_name: 60
with --contacts --head-images --self wxid_ebuffjjcrcmv21:
conversation_local_avatar objects: 583
sender_local_avatar objects: 516
avatar files written: 720
structured field hits:
app.action: 53
app.app_id: 15
app.file_extension: 11
```

真实 `contact.db.sqlite` 群成员城市分布验证：

```text
room: C++ Joie de Coding
members: 436
known locations: 4
unknown locations: 432
known-only city buckets: 4
```

当前边界：

```text
WAL 合并已接入 verify_dbs；salt/checksum 校验失败会跳过 WAL，quick_check 不通过会自动回退为只解主库
结构化字段覆盖常见字段；未知 XML 字段仍通过 content/raw_content_hex 保留
chat_room.ext_buffer 当前只解析已确认的成员 username 和群内显示名字段，未知 protobuf 字段保留后续确认
头像本地缓存已支持 head_image.db 的 image_buffer；尚未关联 temp/head_image 中不在数据库内的临时文件
is_outgoing 需要传入 --self <username> 才能在当前真实 schema 中稳定修正自身发送消息
```

## 图片解密

图片解密模块：

```text
include/ksana/core/image_decryptor.h
src/core/image_decryptor.cpp
```

当前支持：

```text
明文 jpg/png/gif/webp/bmp/tif/hevc 识别
经典单字节 XOR 图片 key 自动探测
BMP 头部二次校验，避免 V2 文件误判成 BMP
V1 格式自动解密，固定 AES key 与参考项目一致
V2 格式解密接口，需要外部传入 16 字节 AES key
传入显式 XOR key 解密
批量扫描目录，并保留相对目录结构
带 AES key 的 V2 批量扫描目录
```

公开接口：

```cpp
auto key = ksana::core::detect_image_xor_key("image.dat");
auto result = ksana::core::decrypt_image("image.dat", "output");
auto results = ksana::core::decrypt_images("input_dir", "output");
```

如果已经知道 XOR key：

```cpp
auto result = ksana::core::decrypt_image("image.dat", "output", std::byte{0x12});
```

如果是 V2 格式并且已经拿到图片 AES key：

```cpp
std::vector<std::byte> aes_key = ...; // 16 bytes
auto result = ksana::core::decrypt_image_v2("image.dat", "output", aes_key);
auto results = ksana::core::decrypt_images("input_dir", "output", aes_key);
```

示例工具：

```text
examples/src/verify_images.cpp
```

用法：

```powershell
.\build_current\examples\Debug\verify_images.exe "C:\path\to\image_or_dir"
.\build_current\examples\Debug\verify_images.exe "C:\path\to\image_or_dir" "output" "16-byte-ascii-key"
.\build_current\examples\Debug\verify_images.exe "C:\path\to\image_or_dir" "output" "32-byte-hex-key"
```

实测当前微信 4.x 的 `msg\attach` 下 `.dat` 文件前缀形如：

```text
07 08 56 32 08 07 00 04 ...
```

这是 V1/V2 系列图片格式。V1 使用固定 AES key，已支持自动解密；V2 需要从外部提供
16 字节 AES key。没有 V2 AES key 时，模块不会把 V2 文件按 XOR/BMP 误判输出。
### 图片资源定位

新增资源定位模块：

```text
include/ksana/core/image_resource.h
src/core/image_resource.cpp
```

负责把消息资源里的图片信息映射到 `msg\attach` 下的实际 `.dat` 文件：

```cpp
auto md5s = ksana::core::extract_image_md5s(packed_info);
auto candidates = ksana::core::find_image_resources(attach_root, image_md5);
auto candidates = ksana::core::find_image_resources(attach_root, username, image_md5);
auto preferred = ksana::core::select_preferred_image_resource(candidates);
```

规则：

```text
username -> md5(username) -> attach 子目录
packed_info -> 提取 32 位图片 md5
md5.dat     -> original
md5_h.dat   -> high
md5_t.dat   -> thumb
优先级：original > high > thumb，同级取文件更大的候选
```

验证工具：

```powershell
.\build_current\examples\Debug\verify_image_resources.exe "C:\path\to\msg\attach" "image-md5"
.\build_current\examples\Debug\verify_image_resources.exe "C:\path\to\msg\attach" "image-md5" "username"
```

实测：用真实 `msg\attach` 和图片 md5 可以定位到对应 `_t.dat` 文件。



### 图片恢复编排

新增恢复模块：

```text
include/ksana/core/image_recovery.h
src/core/image_recovery.cpp
examples/src/recover_images.cpp
```

核心接口：

```cpp
ksana::core::image_recovery_options options;
options.attach_root = "C:/path/to/msg/attach";
options.output_dir = "output";
options.v2_aes_key = aes_key; // 可选；V2 可手动传入，也可尝试自动查找
options.auto_find_v2_aes_key = true;

std::vector<ksana::core::image_message_resource> messages = ...;
auto results = ksana::core::recover_images(messages, options);
```

流程：

```text
MessageResourceInfo.packed_info
-> 提取图片 md5
-> username 定位 attach 子目录
-> 查找 md5.dat / md5_h.dat / md5_t.dat
-> 选择 original/high/thumb 最优资源
-> 调用图片解密模块输出图片
```

示例工具直接链接 SQLite3 C API 读取解密后的 `message_resource.db.sqlite`：

```powershell
.\build_current\examples\Debug\recover_images.exe "message_resource.db.sqlite" "C:\path\to\msg\attach" "output"
.\build_current\examples\Debug\recover_images.exe "message_resource.db.sqlite" "C:\path\to\msg\attach" "output" "16-byte-or-32-hex-v2-key"
```

实测结果：

```text
messages: 480
image refs: 480
resources found: 414
decrypted: 0
```

`decrypted: 0` 的原因是当前真实样本为 V2 图片，未提供 V2 AES key；此时模块只定位资源，不误输出错误图片。

### V2 图片 AES Key 查找

新增 key 查找模块：

```text
include/ksana/core/image_key_finder.h
src/core/image_key_finder.cpp
examples/src/find_image_v2_keys.cpp
```

公开接口：

```cpp
auto keys = ksana::core::find_image_v2_keys();
auto keys = ksana::core::find_image_v2_keys_for_images({"image_v2.dat"});
auto keys = ksana::core::find_image_v2_keys_for_directory("msg/attach");
auto keys = ksana::core::find_image_v2_keys_for_images({"image_v2.dat"}, {pid});
```

当前实现：

```text
扫描 Weixin.exe / WeChat.exe 进程内存
匹配 32 位 hex ASCII 候选
候选按 16 字节 ASCII AES key 使用
用真实 V2 图片调用 validate_image_v2_key 验证
验证成功后才返回 key
恢复流程未手动传 v2_aes_key 时，会自动尝试查找
```

验证工具：

```powershell
.\build_current\examples\Debug\find_image_v2_keys.exe "C:\path\to\v2.dat"
.\build_current\examples\Debug\find_image_v2_keys.exe "C:\path\to\msg\attach"
.\build_current\examples\Debug\find_image_v2_keys.exe "C:\path\to\v2.dat" 12345
```

已验证：

```text
构建通过
主 Weixin.exe / WeChat.exe 扫描完成，未找到可验证 V2 key
支持指定 pid 扫描单个 WeChatAppEx 进程
```

未完成：

```text
还没有在真实微信进程中定位到 V2 AES key
尚未确认 V2 key 是否一定以 32 位 hex ASCII 存在于内存
WeChatAppEx 子进程数量多、内存大，全部扫描耗时过长；需要逐个 pid 验证或进一步缩小内存区域
尚未实现 raw 16-byte key 模式扫描
尚未完成 decrypted > 0 的真实 V2 恢复验证
```

当前成熟度：

```text
XOR / V1 / V2 解密算法：已实现
资源定位：已实现并用真实 attach 验证
恢复编排：已实现并用 message_resource.db.sqlite 验证到资源定位阶段
V2 key 自动获取：接口和扫描框架已实现，真实 key 命中尚未验证
```

## 当前接续上下文

本节用于新会话接手，不是功能说明。

### 工作区和构建

```text
当前项目路径：D:\MilesLi\ksana
旧路径：D:\Miles Li\ksana，不再使用
当前可用构建目录：build_current
旧 build 目录缓存了旧路径，直接 cmake --build build 可能报 CMakeCache 路径不一致
OpenSSL root：D:\softwares\OpenSSL 3.5 LTS
SQLite3 prefix：D:\tools\vcpkg\installed\x64-windows
clang-format：C:\Program Files\LLVM\bin\clang-format.exe
```

推荐命令：

```powershell
cmake -S . -B build_current -DCMAKE_BUILD_TYPE=Debug -DOPENSSL_ROOT_DIR="D:\softwares\OpenSSL 3.5 LTS" -DCMAKE_PREFIX_PATH="D:\tools\vcpkg\installed\x64-windows"
cmake --build build_current --config Debug
& "C:\Program Files\LLVM\bin\clang-format.exe" -i <files>
```

不要依赖 PATH 里的 clang-format；之前 PATH 上有 OHOS 15 版本，配置不兼容。

### 真实测试路径

```text
微信数据根：C:\Users\ligx\Documents\xwechat_files\wxid_ebuffjjcrcmv21_41d8
数据库目录：C:\Users\ligx\Documents\xwechat_files\wxid_ebuffjjcrcmv21_41d8\db_storage\message
图片 attach：C:\Users\ligx\Documents\xwechat_files\wxid_ebuffjjcrcmv21_41d8\msg\attach
```

真实 V2 样本：

```text
C:\Users\ligx\Documents\xwechat_files\wxid_ebuffjjcrcmv21_41d8\msg\attach\3543980204986b78e4e270d88f48707a\2025-06\Img\979547668750f0a739e0b2d2dc369b1e_t.dat
header：07 08 56 32 08 07 00 04 00 00 00 07 00 00 01 ...
md5：979547668750f0a739e0b2d2dc369b1e
```

### 已验证过的结果

数据库：

```text
verify_dbs --all 曾解密 17 个数据库
普通 DB sqlite integrity_check ok
FTS DB 因微信自定义 tokenizer 会报错，不代表解密失败
message_resource.db 可解密为 sqlite
```

`message_resource.db` 表结构：

```sql
CREATE TABLE MessageResourceInfo(
  message_id INTEGER PRIMARY KEY AUTOINCREMENT,
  chat_id INTEGER,
  sender_id INTEGER,
  message_local_type INTEGER,
  message_create_time INTEGER,
  message_local_id INTEGER,
  message_svr_id INTEGER,
  message_origin_source INTEGER,
  packed_info BLOB
);

CREATE TABLE MessageResourceDetail(
  resource_id INTEGER PRIMARY KEY AUTOINCREMENT,
  message_id INTEGER,
  type INTEGER,
  size INTEGER,
  create_time INTEGER,
  access_time INTEGER,
  status INTEGER,
  data_index TEXT,
  packed_info BLOB
);
```

恢复链路测试结果：

```text
message_resource.db.sqlite + 真实 msg\attach：
messages: 480
image refs: 480
resources found: 414
decrypted: 0
```

`decrypted: 0` 的原因是样本为 V2 且没有拿到 V2 AES key。

### 已踩坑点

```text
之前 decoded images: 690 是误判：V2 文件被当作 BMP 输出，不是真解密
修 BMP 校验后，真实 attach 无 V2 key 时 decoded images: 0，这是正确行为
md5 前 16 字节不是 V2 AES key，已用样本验证失败
参考项目 decode_image.py 只使用传入的 V2 AES key，没有实现自动获取
参考项目说明 V2 AES key 来自微信进程内存
```

V1 固定 key 已修为参考项目一致：

```text
cfcd208495d565ef
```

V2 文件格式已实现：

```text
magic：07 08 56 32 08 07
header：6B magic + uint32 aes_size + uint32 xor_size + 1B padding
AES：AES-128-ECB
AES key：外部 16 字节 key
xor key：默认 0x88
```

### 当前 V2 Key Finder 状态

新增文件：

```text
include/ksana/core/image_key_finder.h
src/core/image_key_finder.cpp
examples/src/find_image_v2_keys.cpp
```

已接入：

```text
image_recovery_options::auto_find_v2_aes_key = true
recover_images 未传 v2_aes_key 时会尝试自动查找
```

已跑过：

```text
扫描 Weixin.exe / WeChat.exe：约 45 秒，结果 verified image v2 keys: 0
扫描全部 WeChatAppEx：超时
已增加指定 pid 扫描能力，但逐个 WeChatAppEx 测试被中断，未完成
```

当时看到的微信相关进程：

```text
Weixin.exe：多个进程，主进程内存约 700MB
WeChatAppEx.exe：多个子进程，单进程工作集约 370MB - 790MB
```

### 下一步建议

优先顺序：

```text
1. 用 find_image_v2_keys.exe 指定单个 WeChatAppEx pid，逐个验证真实 V2 样本
2. 如果仍找不到，扩展扫描模式：除 32 位 hex ASCII 外，增加 raw 16-byte 候选
3. raw 16-byte 不要全量暴力枚举；要结合上下文特征收窄，比如 V2 magic、文件 md5、附近字符串、路径片段
4. 找到 key 后，用 verify_images.exe 解单个 V2 样本，确认输出文件头
5. 再跑 recover_images.exe，目标是 decrypted > 0
6. 成功后清理 build_current\image_probe / recovered_images / build\verify_output 等测试产物
```

指定 pid 扫描命令：

```powershell
Get-Process WeChatAppEx -ErrorAction SilentlyContinue | Select-Object ProcessName,Id,WorkingSet64,PrivateMemorySize64,Path
.\build_current\examples\Debug\find_image_v2_keys.exe "C:\Users\ligx\Documents\xwechat_files\wxid_ebuffjjcrcmv21_41d8\msg\attach\3543980204986b78e4e270d88f48707a\2025-06\Img\979547668750f0a739e0b2d2dc369b1e_t.dat" <pid>
```

单图解密验证命令：

```powershell
.\build_current\examples\Debug\verify_images.exe "C:\Users\ligx\Documents\xwechat_files\wxid_ebuffjjcrcmv21_41d8\msg\attach\3543980204986b78e4e270d88f48707a\2025-06\Img\979547668750f0a739e0b2d2dc369b1e_t.dat" build_current\image_probe "16-byte-or-32-hex-v2-key"
```

恢复链路验证命令：

```powershell
.\build_current\examples\Debug\verify_dbs.exe "C:\Users\ligx\Documents\xwechat_files\wxid_ebuffjjcrcmv21_41d8\db_storage\message\message_resource.db"
Copy-Item -LiteralPath "build\verify_output\message_resource.db.sqlite" -Destination "build_current\mr.sqlite" -Force
.\build_current\examples\Debug\recover_images.exe build_current\mr.sqlite "C:\Users\ligx\Documents\xwechat_files\wxid_ebuffjjcrcmv21_41d8\msg\attach" build_current\recovered_images
```

## 朋友圈内容获取

当前 `moment` 分支新增了朋友圈内容的最小读取链路。

新增文件：

```text
include/ksana/core/moment.h
src/core/moment.cpp
examples/src/export_moments.cpp
examples/src/print_moments.cpp
examples/src/print_my_moments.cpp
```

已接入：

```text
discover_sns_databases()
ksana::core::export_moments()
ksana::core::download_moment_media()
moment_row -> moment_post 解析
rawXml/content 中的正文、媒体、点赞、评论、评论表情、位置解析
朋友圈媒体 URL 规范化
朋友圈媒体和缩略图下载
朋友圈媒体尺寸、大小、LivePhoto 元数据解析
```

库级 API：

```cpp
ksana::core::moment_export_options options;
options.sns_db_path = "sns.db.sqlite";
options.limit = 50;

auto posts = ksana::core::export_moments(options);

options.username = "wxid_xxx";
ksana::core::export_moments(options, [](ksana::core::moment_post post) {
  // consume post
});

ksana::core::moment_media_download_options media_options;
media_options.output_dir = "moment_media";
media_options.include_thumbnails = true;
media_options.include_live_videos = true;
media_options.allow_insecure_http_fallback = true;

for (const auto& post : posts) {
  auto results = ksana::core::download_moment_media(post, media_options);
}
```

`export_moments` 示例读取的是已解密后的 `sns.db.sqlite`，输出完整 JSON，包含媒体、点赞、评论、评论表情和位置：

```powershell
.\build_verify\examples\Debug\verify_dbs.exe "C:\Users\ligx\Documents\xwechat_files\<account>\db_storage\sns\sns.db"
.\build_verify\examples\Debug\export_moments.exe "build\verify_output\sns.db.sqlite" 50
```

媒体下载示例会先读取朋友圈，再按每条媒体返回逐项下载结果；单个 URL 失败不会中断整批：

```powershell
.\build_verify\examples\Debug\download_moment_media.exe "build\verify_output\sns.db.sqlite" "build\moment_media" 50 --thumbs --live
```

也可以用一键示例自动发现默认路径、解密首个可用 `sns.db`，并直接输出前 20 条。
输出只包含昵称、发布时间和发布内容：

```powershell
.\build_verify\examples\Debug\print_moments.exe
```

如果只看当前账号自己的朋友圈：

```powershell
.\build_verify\examples\Debug\print_my_moments.exe
```

输出顺序按解析出的 `createTime` 倒序排列。参考 WeFlow 的处理方式，朋友圈分页应以
`createTime` 作为时间游标；当前示例会先读取一批记录，解析 XML 得到发布时间，再排序后截取前
20 条。

Windows 下该示例会把控制台输出切到 UTF-8；如果仍遇到乱码，可以先执行
`chcp 65001` 后再运行。

该示例会把解密库写到：

```text
build\moment_output\<account>_sns.db.sqlite
```

实现边界：

```text
1. core 直接链接 SQLite3 C API，不再调用 sqlite3.exe。
2. SnsTimeLine 字段名按常见候选自动探测，适配不同版本时可能还要继续补列名。
3. examples 只负责 CLI、解密编排和输出，朋友圈读取与筛选逻辑已下沉到 core API。
4. rawXml 解析使用宽容规则，先提取可稳定识别的正文、媒体、点赞、评论和位置。
5. 媒体下载支持 file/http/https URL；HTTP 下载当前优先使用 Windows WinHTTP，HTTPS 在 WinHTTP 失败时会尝试 URLMon。
6. 已支持普通媒体、缩略图和 LivePhoto 视频下载、覆盖控制、已存在文件跳过、逐项失败结果。
7. 微信 SNS CDN 存在 HTTPS GET 失败但 HTTP GET 可用的样本，`allow_insecure_http_fallback`
   默认开启，可用 `--no-http-fallback` 关闭。
8. LivePhoto 已解析和下载可见视频 URL；只有 fileid 而没有 URL 的样本还需要后续确认 CDN 换取方式。
9. ISAAC64 解密尚未接入。
```

后续待补样本：

```text
1. LivePhoto 样本：需要 <live> 中存在非零 duration/size，或非空 videoUrl/fileid/md5。
2. 视频朋友圈样本：需要 type=15 或明确视频媒体，覆盖视频 URL、缩略图、token、key、encIdx。
3. SNS CDN 失败样本：需要更多 HTTPS 失败、HTTP 400/403、疑似过期或需授权的 qpic.cn URL。
4. 加密媒体样本：需要非空 key/encIdx 或疑似 ISAAC64 字段，用于确认解密输入输出。
5. 多图/混合媒体样本：需要一条朋友圈多个 <media>，覆盖图文链接、纯图、多图、视频/图混合。
```

如果需要脱敏，优先保留 `<ContentObject>`、`<mediaList>`、`<media>`、`<live>`
相关节点；用户名、正文、点赞和评论可以删除。

清理命令：

```powershell
$workspace=(Resolve-Path ".").Path
$targets=@("build\verify_output","build_current\mr.sqlite","build_current\recovered_images","build_current\image_probe","build\image_verify_output","build_current\image_verify_output")
foreach($item in $targets){
  if(Test-Path $item){
    $target=(Resolve-Path $item).Path
    if(-not $target.StartsWith($workspace,[System.StringComparison]::OrdinalIgnoreCase)){ throw "refuse" }
    Remove-Item -LiteralPath $target -Recurse -Force
  }
}
```
