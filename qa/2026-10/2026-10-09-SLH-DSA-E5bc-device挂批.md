# 2026-10-09 — E5b/E5c device Sign 挂批（CPU 闭环 · WOTS SIM 旁证）

关键字：**ForsSign PRF 批** · **WOTS PK 同一步批** · device · **未关 SIGN-VEC**（缺 Sign SIM）

## 实现

| 开关 | 作用 | 默认 |
|------|------|------|
| `SLH_FORS_PRF_BATCH` | `ForsSign`：k 路 FORS_PRF 一批；auth 仍标量 `ForsNode` | ON |
| `SLH_WOTS_PK_BATCH` | `XmssNode` / `WotsPkgenLeaf0`：len=35 同一步 PRF+15×F | ON |

入口：`probe-f205-slhdsa-shake-device` · `include/slh_fors_prf_batch.hpp` · `slh_wots_pk_batch.hpp`

## CPU vs liboqs

| 模式 | 128f | 128s |
|------|------|------|
| sign | **PASS** σ=17088 | **PASS** σ=7856 |
| keygen | **PASS** | — |
| verify | **PASS** accept | — |
| wots | **PASS** | — |

日志：`/opt/cursor/artifacts/e5b-*` · `e5c-*-cpu.log`

## SIM（WOTS leaf0 旁证）

| 路径 | Total tick | 相对标量 device |
|------|-----------:|----------------:|
| 标量 device wots（历史） | 3365080 | 1× |
| hash-batch `wots_leaf0` | 3322365 | 0.987× |
| **device + WOTS_PK_BATCH** | **3477036** | **1.033×**（略慢） |

权威：`e5c-wots-pk-batch-sim.log` · PASS pk。  
解读：单 leaf0 上 ProcessInline+TPipe 开销未胜过标量 `Shake256OneShotSafe`；多 leaf 的 `XmssNode` 复用 scratch 才是 Sign/KeyGen 的期望摊销点。全量 Sign SIM 仍未跑。

## CT

`C-SLHDSA-SIGN-VEC-SIM` **仍** `tests_ok=false`（需 Sign SIM vs liboqs）。  
本刀推进：device 骨架已挂 FORS/WOTS 批；CPU 签名字节 = liboqs。
