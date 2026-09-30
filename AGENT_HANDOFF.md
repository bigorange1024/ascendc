# AGENT_HANDOFF

**日期**：2026-09-30  
**分支**：`main`

---

## ★ 当前

- **stable** ML-DSA-87 aiv-ntt KeyGen/Sign/Verify 已晋级：CPU `MULTI_INST=1`+`2` 全绿；customspec+PDF+baseline-registry 齐
- incubating `exp-*` **保留**（CPU+SIM 证据）
- **下一刀（上机）**：incubating+stable 一并测  
  - 单核单用例 `MULTI_INST=1`  
  - 满核每核一例 `MULTI_INST≤40`（910B3 量级）  
  三算子 × 两档；禁改 AscendC 业务核

## ★ NPU 口径（用户钉）

| 档 | 命令 |
|----|------|
| 单核单用例 | `MULTI_INST=1 bash run.sh -r npu -v Ascend910B3` |
| 满核每核一例 | `MULTI_INST=40 bash run.sh -r npu -v Ascend910B3`（按卡 AIV 数改 N） |

路径：`examples/stable/ml-dsa/ml-dsa-87/aiv-ntt/stable-fips204-mldsa-{keygen,sign,verify}-aiv-ntt-87/`  
登记表：`docs/specs/fips204-mldsa87-aiv-ntt-baseline-registry.md`
