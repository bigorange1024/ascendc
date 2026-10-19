# AGENT_HANDOFF

**日期**：2026-10-19  
**分支**：`main`  
**机时**：**不用了**（P2a 仅 SIM/CPU；多 AIV 真并行待 NPU；禁 keepalive）

## ★ 进行中 — P2a 吞吐向哈希（跨 203/204/205）

| 项 | 状态 |
|----|------|
| KPI | 单核独立 HashF/s |
| 探针 | `bridge_oneshot_shard` |
| CPU | shard `1:35`×5 AIV **PASS** |
| SIM 单核 | batch 1/5/7/35 **PASS** · tick/msg≈5.9k–6.6k |
| SIM 多 AIV | **阻塞**：稳定仅 1/N 核对拍；旧 oneshot MI>1 假绿 |
| 下一刀 | NPU ΣTD（「要用」）后再议 P2b |
| 日志 | [`qa/2026-10/2026-10-19-P2a-多AIV分片OneShot-SIM.md`](qa/2026-10/2026-10-19-P2a-多AIV分片OneShot-SIM.md) |

## ★ 当日完成 — SHAKE-192/256 横切实验（incubating）

| 项 | 状态 |
|----|------|
| 范围 | incubating × shake-192f/256f/256s × KG/Sign/Ver · `kN=24/32` tile=2 |
| CPU | 全绿（192 先前 + 256 **12/12**） |
| NPU | **9/9 PASS** · msprof lean `1:1`/`1:8` |
| stamp | `slhdsa_crossbatch_192_256_20261019T074303Z` |
| 读数 | K8/K1 ≈0.99–1.12×；**闸门 ≥1.05× 整体未过 → 不晋级 stable / 不写主表** |
| 日志 | [`qa/2026-10/2026-10-19-SLH-DSA-SHAKE-192横切实验.md`](qa/2026-10/2026-10-19-SLH-DSA-SHAKE-192横切实验.md) |

## ★ 当日完成 — FIPS 205 stable `BATCH_INST` NPU 复测

| 项 | 状态 |
|----|------|
| 范围 | stable × shake/sha2 × 六参数 × KG/Sign/Ver |
| 结果 | **108/108 PASS**（corr + msprof lean） |
| stamp | `slhdsa_batch_allparams_stable_20261019T030135Z` |
| 读数 | SHAKE-128* K8/K1 ≈1.12–1.24×；其余 ≈1.0×（与表 B 同口径） |
| 日志 | [`qa/2026-10/2026-10-19-SLH-DSA-stable-BATCH_INST-NPU复测.md`](qa/2026-10/2026-10-19-SLH-DSA-stable-BATCH_INST-NPU复测.md) |
| 主表 | [`qa/pqc_operators_perf.md`](qa/pqc_operators_perf.md) §7/§8 **表 B** 已换成 stable 2026-10-19 msprof 数 |

## ★ 下一主线 — FIPS 203 / 204 批处理

见 [`qa/2026-10/2026-10-19-FIPS203-204批处理下一步.md`](qa/2026-10/2026-10-19-FIPS203-204批处理下一步.md)。  
205 stable 已收尾；192/256 横切保留 incubating 正确性，不晋级。

## ★ 仍有效 — ML-DSA `RUN_ITERS`（2026-10-16）

54/54 PASS · [`qa/2026-10/2026-10-16-ML-DSA-44-Verify-每核RUN_ITERS计划.md`](qa/2026-10/2026-10-16-ML-DSA-44-Verify-每核RUN_ITERS计划.md)

## ★ 机时纪律

问机状态首句只能「要用 / 不用了」。测完禁 keepalive。
