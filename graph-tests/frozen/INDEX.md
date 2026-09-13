# graph-tests/frozen — 否决路线 / 错误实现 / 不可再用用例

对齐 [`ascendc-tests/frozen`](../../ascendc-tests/frozen/INDEX.md)：`frozen-<名>/` + `FROZEN.md`。  
**禁止使用、禁止参考实现/路线。** 活跃入口仅 [`../INDEX.md`](../INDEX.md)。  
闲置但**非否决**的历史资料进 [`../history/`](../history/INDEX.md)，不要混进本目录。

| 目录 | 原角色 | 关闭原因（摘要） | 继任 |
|------|--------|------------------|------|
| [frozen-hang-rewrite-2026-09/](frozen-hang-rewrite-2026-09/FROZEN.md) | 根目录旧 `graph_tests` hang toys E01–E20 + npu_suite | 否决旁路取证实现 | `enc_cann_ntt` EN16/EP07 · `aiv-kem-vector-sim` |
| [frozen-gt-20260903-probes/](frozen-gt-20260903-probes/FROZEN.md) | `GT-20260903-*` + `NPU-TRIP-20260903-skel1` | 早期卡死探针文档包，已关 | 同上 |
| [frozen-enc-related-hang-rewrite/](frozen-enc-related-hang-rewrite/FROZEN.md) | 原 `enc_related/` RB-T*/ER* | 旧 hang 重写拼装线，否决 | EN16/EP07 · AE-E/AE-P |
| [frozen-EN13-encrypt-liboqs-cross/](frozen-EN13-encrypt-liboqs-cross/FROZEN.md) | `enc_cann_ntt/EN13-*` | 多 launch 接线否决为交付 | EN16-encrypt-1launch |
