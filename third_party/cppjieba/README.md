# cppjieba (vendored subset)

- [cppjieba v5.6.7](https://github.com/yanyiwu/cppjieba/tree/b3602bef7d1f67521a61788a74fb5801a0e62cd3): `MixSegment` and its transitive headers, `dict/jieba.dict.utf8`, `dict/hmm_model.utf8`. See `LICENSE.cppjieba` and `LICENSE.jieba` for the upstream [Jieba](https://github.com/fxsjy/jieba) data.
- [limonp](https://github.com/yanyiwu/limonp/tree/9d74077dfcdf8073536c97a00bb79d7a3c3fdaba): the four headers required by this version of cppjieba. See `LICENSE.limonp`.

Keep the headers and data at matching revisions. The GUI and its tests embed both models and all three notices in Qt resources. The build does not download dependencies. Application-specific vocabulary and phrases live in `apps/ksana-ui/resources/chat-*.txt`; conversation-derived terms are never added to these files.
