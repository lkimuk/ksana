# WeFlow 文章归档

- Source: https://doc.weflow.top/
- App bundle: https://doc.weflow.top/assets/index-CuoIFGQ5.js
- Articles: 24

## Articles

1. [一切的起点](01-00-introduction.md) - 一份循序渐进的微信底层架构与机制分析
2. [message_*.db 字段详解](02-wechat-db-message.md) - 消息分片字段释义
3. [session.db 字段详解](03-wechat-db-session.md) - 会话与未读状态字段释义
4. [contact.db 字段详解](04-wechat-db-contact.md) - 联系人与群关系字段释义
5. [sns.db 字段详解](05-wechat-db-sns.md) - 朋友圈字段释义
6. [message_fts.db 字段详解](06-wechat-db-message-fts.md) - 全文检索字段释义
7. [emoticon.db 字段详解](07-wechat-db-emoticon.md) - 表情资源字段释义
8. [media_*.db 字段详解](08-wechat-db-media.md) - 语音数据字段释义
9. [hardlink.db 字段详解](09-wechat-db-hardlink.md) - 图片与视频映射字段释义
10. [head_image.db 字段详解](10-wechat-db-head-image.md) - 头像字段释义
11. [微信目录存放位置解析](11-wechat-directory-storage-location-analysis.md) - 对于数据库结构的总结
12. [聊天图片 DAT 解密机制](12-wechat-legacy-chat-image-dat-decrypt.md) - 从 .dat 到可查看图片的版本识别、分段解密与格式还原
13. [朋友圈解析机制](13-wechat-legacy-sns-parse.md) - 从 SnsTimeLine 原始记录到可读帖子、媒体与互动信息
14. [朋友圈媒体下载与解密](14-wechat-legacy-sns-decrypt-download.md) - 图片、视频、LivePhoto 与评论表情的下载与还原流程
15. [聊天语音解密机制](15-wechat-legacy-chat-voice-decrypt.md) - 从 Msg_* 语音消息到 VoiceInfo 原始语音的跨库定位链路
16. [商店表情解析与无 URL 处理](16-wechat-store-emoji-parse-fallback.md) - 从消息列提取 md5/url，到 emoticon.db 回填与本地缓存兜底
17. [扩展消息类型](17-wechat-legacy-message-taxonomy.md) - 文本、媒体、系统与扩展消息的统一判型规则
18. [3.1 Windows：数据库密钥挂点定位机制](18-wechat-key-acquisition-windows.md) - 从字符串引用链到版本特征回退的双通道定位
19. [3.2 macOS：数据库密钥挂点定位机制](19-wechat-key-acquisition-macos.md) - 基于 ARM64 语义形态的候选收敛与严格校验
20. [3.3 Linux：数据库密钥挂点定位机制](20-wechat-key-acquisition-linux.md) - ELF 静态扫描定位 targetVA，再映射到进程绝对地址
21. [3.4 图片 AES/XOR 密钥获取](21-wechat-image-aes-xor-key-acquisition.md) - 先取 code，再用 wxid 推导并验真；失败时走内存兜底
22. [三、密钥获取机制总览](22-wechat-key-acquisition-main.md) - 先区分数据库密钥与图片密钥，再按系统执行获取流程
23. [联系与支持](23-98-contact-support.md) - 与我们交流，支持项目发展
24. [致谢](24-99-acknowledgments.md) - 致敬那些曾为这片荒原点亮过火把的人
