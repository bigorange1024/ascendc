# STATUS — probe-stable-ops-950

| 日期 | 状态 |
|------|------|
| 2026-11-05 | **kem-ops12 = 36/36 PASS** on HiDevLab Ascend950PR_9599 + CANN 9.1（fail-fast 矩阵 `failfast-20261105T104527Z`）。 |
| 2026-11-05 | 冒烟：`smoke-ep-cube-768` / `smoke-ep-aiv-768` PASS。 |
| 2026-11-05 | **950 适配修复（probe 树）**：Fix-D1 Basemul/InvNtt/Duplicate 首用预热（aiv encaps/encrypt/keygen/decrypt/decaps）；cube MIX `TraceMark`/`GmStoreU32` 改 DataCopy（裸 `__gm__` 店对 Host 不可见）；host：`gen_data` repo-root 不依赖 AGENTS.md；补齐 numpy/libssl/liboqs refs/`kernel-run-timeout`/`liboqs_pke_vs_ascendc_verify.py`。 |
| | 默认 SOC=`Ascend950PR_9599`；`run.sh` 强制 CANN 9.1；矩阵 **FAIL_FAST=1**。**未 push**（按用户要求）。 |

## 与批处理树对照

| | 本探针 | `probe-f203/f204-*-batch-950` |
|--|--------|-------------------------------|
| 代码血统 | 自研 stable AscendC | 第三方批处理提取 |
| 目标 | 单实例（及原 stable 语义）上 950 跑通 | 大 batch Host API 吞吐 |
| 真机 | **kem-ops12 36/36 绿** | 已 36/36 · suite-all 144/144 |

## 下一步

1. （可选）`dsa18` fail-fast  
2. 性能另表（禁止写入 910 by-route；禁止与批处理 ops/s 混表）  
3. RegTensor 改造仍单独立项，非本探针范围  
