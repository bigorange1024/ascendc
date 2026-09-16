# 2026-09-16 — incubating ML-KEM-768/512 整包风险冻结

**判决**：冻结 `examples/incubating/ml-kem/ml-kem-768/` 与 `…/ml-kem-512/` 整包。

**原因**：预研与 stable 算子 Encaps/Decaps 均出现 NPU **卡死**；768/512 **未上机充分验证**，不能排除同构风险。先冻结，避免继续当活跃入口或上机默认路径。

**落点**：

| 原路径 | 冻结包 |
|--------|--------|
| `examples/incubating/ml-kem/ml-kem-768/` | [`examples/frozen/frozen-exp-mlkem-768-incubating/`](../../examples/frozen/frozen-exp-mlkem-768-incubating/FROZEN.md) |
| `examples/incubating/ml-kem/ml-kem-512/` | [`examples/frozen/frozen-exp-mlkem-512-incubating/`](../../examples/frozen/frozen-exp-mlkem-512-incubating/FROZEN.md) |

**未迁**：`ascendc-tests/history/ml-kem/ml-kem-{768,512}/` 探针树仍在。  
**活跃预研**：仅 `examples/incubating/ml-kem/ml-kem-1024/`。  
**脚本**：`exp_kem{512,768}_liboqs_roundtrip.sh`、`npu_kem_textbook_list.txt` 默认路径已改指向 frozen（**非**上机推荐）。

解冻须用户明示，并先完成 NPU Encaps/Decaps 卡死根因或等价闸门。
