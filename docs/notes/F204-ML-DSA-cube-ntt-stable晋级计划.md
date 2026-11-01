# ML-DSA · cube-ntt · stable 晋级计划

**状态**：完成（2026-10-07 · CPU+SIM 24/24 PASS · 已落树；**2026-10-08 · stable NPU 单核+满核 18/18 PASS**）  
**授权**：用户钉死「把 cube 版 ml-dsa 全部的 stable 算子和文档和 CPU/SIM 测试要完成」+「上机测试」；只在 `main`，完成后 commit/push。  
**范围**：把已 NPU 满核绿的 incubating `exp-fips204-mldsa-{keygen,sign,verify}-cube-ntt-{44,65,87}` **复制晋级**为 `examples/stable/.../stable-*`；**禁止**从 aiv 改常量硬套。

**对照**：[`F204-ML-DSA-44-65-stable晋级计划.md`](F204-ML-DSA-44-65-stable晋级计划.md)（aiv 先例）· incubating Cube NPU §5.1 · PackSig/KeyGenPack/WriteOk 本地+DataCopy。

---

## 0. 为何现在可以晋级

| 证据 | 44 | 65 | 87 |
|------|----|----|-----|
| incubating CPU+SIM ACVP | ✓ | ✓ | ✓ |
| incubating NPU 单核+满核 N=20（§5.1） | ✓ | ✓ | ✓ |
| PackSig / KeyGenPack / WriteOk DataCopy 修 | ✓ | ✓ | ✓ |
| **stable** CPU+SIM（含 Verify reject） | ✓ | ✓ | ✓ |
| **stable** NPU 单核+满核 N=20（perf §5/§6） | ✓ | ✓ | ✓ |

**口径**：stable 落树 + CPU/SIM + **stable 树 NPU 复采**（[`pqc_operators_perf_910B3.md`](../../qa/pqc_operators_perf_910B3.md) §5/§6）= Cube ML-DSA 交付闭环。incubating 原始 artifacts 保留，**不**再进现行性能表。

---

## 1. 复制映射

| 源 | 目标 |
|----|------|
| `examples/incubating/ml-dsa/ml-dsa-{ps}/cube-ntt/exp-fips204-mldsa-{op}-cube-ntt-{ps}/` | `examples/stable/ml-dsa/ml-dsa-{ps}/cube-ntt/stable-fips204-mldsa-{op}-cube-ntt-{ps}/` |

`ps ∈ {44,65,87}` · `op ∈ {keygen,sign,verify}` → **9** 目录。  
`exp-*` 原目录保留。排除 `build/ out/ input/ output/ sim_log/ cceprint/ npuchk/ __pycache__/ *.o`。

---

## 2. 测试矩阵（每算子）

```bash
cd examples/stable/ml-dsa/ml-dsa-${PS}/cube-ntt/stable-fips204-mldsa-${OP}-cube-ntt-${PS}
MULTI_INST=1 bash run.sh -r cpu -v Ascend910B4
SIM_DIRECT=1 MULTI_INST=1 bash run.sh -r sim -v Ascend910B4
# Verify 另跑 REJECT
VERIFY_TC=reject SIM_DIRECT=1 MULTI_INST=1 bash run.sh -r sim -v Ascend910B4   # 及 cpu
```

完成判据：9×CPU PASS + 9×SIM accept PASS；Verify×3×reject CPU+SIM PASS。

---

## 3. 文档收束

- `examples/stable/ml-dsa/INDEX.md` · 各 `ml-dsa-{ps}/INDEX.md` · `cube-ntt/INDEX.md`
- 每算子 `STATUS.md`
- `AGENT_HANDOFF.md` · `qa/TODO.md` · `qa/pqc_operators_perf_910B3.md`（stable-only：§5 单实例 · §6 满核）
- 采集脚本：`scripts/hidevlab/mldsa_stable_cube_fullchip_taskdur.sh`
- 原始表：[`qa/artifacts/2026-10-08-mldsa-stable-cube-fullchip/`](../../qa/artifacts/2026-10-08-mldsa-stable-cube-fullchip/)
