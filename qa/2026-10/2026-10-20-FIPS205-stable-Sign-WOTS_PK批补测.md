# 2026-10-20 · stable Sign · WOTS_PK_BATCH 补测与接线

## 人话

| 问题 | 答案 |
|------|------|
| stable 开 `WOTS_PK=1` 有没有加速？ | **接线后有**：N1K1 **397818→352134 µs（−11.5%）** |
| 为何首轮 ON≈OFF？ | stable **只有开关/头文件**，`XmssNode` **未**走 `WotsPkChainsFillBatch` |
| 默认怎么办？ | 已改：`run.sh` **NPU 默认 ON**（对齐 incubating）；CPU/SIM 仍 OFF |

## 补测 round1（未接线 · tip `61902f00`）

stamp `…T085146Z`：OFF 407201 / ON 407211（Δ≈0）——cmake 显示 WOTS_PK=ON，但热路径仍标量。

## 补测 round2（接线后 · tip `ccabc5cc`）

stamp `stable_sign_wots_pk_batch_npu_20261020T085628Z` · Ascend910B3

| WOTS_PK | corr | ΣTD (µs) | ops/s | vs OFF |
|--------:|------|---------:|------:|-------:|
| 0 | PASS | **397818** | 2.514 | — |
| 1 | PASS | **352134** | 2.840 | **−45684（−11.5%）** |

CPU twin：`SLH_WOTS_PK_BATCH=1` liboqs PASS。

## 修改

- `stable-…-sign-aiv-128f`：`WotsPkChainsFill` + `XmssNode` 批接线；`slh_wots_pk_batch.hpp` 补 `kLen`
- `run.sh`：NPU 默认 `SLH_WOTS_PK_BATCH=1`

## 复现

```bash
ROOT=/mnt/workspace/ascendc SOC_VERSION=Ascend910B3 \
  bash scripts/hidevlab/stable_sign_wots_pk_batch_npu_lean.sh
```

## 机时

本刀交付齐 → **不用了**。
