# 2026-10-20 · FIPS205 Sign-192f · XmssNode WOTS_PK_BATCH

## 人话

| 问题 | 答案 |
|------|------|
| 192f 改 `kN=24` 接线后有没有加速？ | **有，中等偏小**：N1K1 **675594→647055 µs（−4.2%）** |
| 比 128f 怎样？ | 128f 约 **−11%～−15%**；192f 绝对省 ~28.5 ms，相对更小 |
| 默认怎么办？ | incubating Sign-192f：**NPU 默认 ON**；CPU/SIM 仍 OFF；**stable 192 仍 kN=16 未接线** |

## 改动

- `exp-…-sign-aiv-192f`：补 `kLen`；`XmssNode`←`WotsPkChainsFillBatch`（已有 `kN=24`）
- `run.sh`：NPU 默认 `SLH_WOTS_PK_BATCH=1`（A/B 后）
- lean：`scripts/hidevlab/sign_192f_wots_pk_batch_npu_lean.sh`

## NPU 结果（Ascend910B3 · tip `f68ad6ab`）

stamp `sign_192f_wots_pk_batch_npu_20261020T092651Z`

| WOTS_PK | corr | ΣTD (µs) | ops/s | vs OFF |
|--------:|------|---------:|------:|-------:|
| 0 | PASS | **675593.780** | 1.480 | — |
| 1 | PASS | **647054.840** | 1.545 | **−28539（−4.22%）** |

口径：ΣTD←msprof；禁 host wall。

## CPU

Cloud twin：`SLH_WOTS_PK_BATCH=0/1` · MULTI_INST=1 · **均 PASS**（liboqs）。

## 解读

- 结构命题成立（n≠16 也能吃到链内 ProcessInline 批）。
- 相对收益小于 128f：单条 F 更重（`2n+32=80`）、整签其它份额更大。
- **不**据此改 stable-192（仍需先把 stable 的 `kN` 从 16 放开）。
- 256f 同机制可复用；未本刀展开。

## 复现

```bash
ROOT=/mnt/workspace/ascendc SOC_VERSION=Ascend910B3 \
  bash scripts/hidevlab/sign_192f_wots_pk_batch_npu_lean.sh
```

## 机时

本刀交付齐 → **不用了**。
