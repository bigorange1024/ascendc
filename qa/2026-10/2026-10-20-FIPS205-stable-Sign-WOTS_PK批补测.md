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

### Round2（Sign-128f · tip `ccabc5cc`）

- `stable-…-sign-aiv-128f`：`WotsPkChainsFill` + `XmssNode` 批接线；`slh_wots_pk_batch.hpp` 补 `kLen`
- `run.sh`：NPU 默认 `SLH_WOTS_PK_BATCH=1`

### Round3（扩展接线 · 跟进）

| 树 | 变更 |
|----|------|
| SHAKE-128f KeyGen / Verify | 同 Sign：`XmssNode`←`WotsPkChainsFillBatch`；NPU 默认 ON |
| SHAKE-128s KeyGen / Sign / Verify | 同上 |
| SHAKE-192/256 全部 | **不接线**；`kLen` 补全（头文件自洽）；`run.sh` 注释标明 n≠16 仍默认关 |
| qa `2026-10-09` 最优哈希路径 | 附录：**SIM 结论不变**；NPU n=16 默认开批 |

## 复现

```bash
ROOT=/mnt/workspace/ascendc SOC_VERSION=Ascend910B3 \
  bash scripts/hidevlab/stable_sign_wots_pk_batch_npu_lean.sh

# CPU twin（显式开批；run.sh 在 cpu 模式默认仍 OFF）
SLH_WOTS_PK_BATCH=1 bash examples/stable/slh-dsa/shake/slh-dsa-shake-128f/aiv/stable-fips205-slhdsa-keygen-aiv-128f/run.sh -r cpu
SLH_WOTS_PK_BATCH=1 bash examples/stable/slh-dsa/shake/slh-dsa-shake-128s/aiv/stable-fips205-slhdsa-sign-aiv-128s/run.sh -r cpu
SLH_WOTS_PK_BATCH=1 bash examples/stable/slh-dsa/shake/slh-dsa-shake-128f/aiv/stable-fips205-slhdsa-verify-aiv-128f/run.sh -r cpu
```

## CPU 冒烟（Cloud · 本轮）

| 树 | WOTS_PK | 结果 |
|----|--------:|------|
| 128f KeyGen | 1 | **PASS** ×5 |
| 128s Sign | 1 | **PASS** ×5 |
| 128f Verify | 1 | **PASS** ×5 |

日志：`/opt/cursor/artifacts/cpu_smoke_wots_pk_batch.log`

## 机时

本刀交付齐 → **不用了**。
