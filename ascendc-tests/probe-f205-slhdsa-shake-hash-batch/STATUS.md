# STATUS — probe-f205-slhdsa-shake-hash-batch

| 项 | 值 |
|----|-----|
| **目的** | E1 Bridge · E2/E3 WOTS · E4 FORS 叶子同层批 |
| **能力** | `BATCH-BRIDGE` · `WOTS-BATCH-SIM` · `FORS-BATCH-SIM` |
| **设备代码** | `library/shared/shake_xof_kernel` + 本目录 UB |
| **NPU** | 后置（`ASCENDC_CASE_SUPPORTS_NPU=0`） |

## E1 Bridge（`SLH_PROBE=bridge`）

| batch | tick | per_msg | vs b×12220 |
|------:|-----:|--------:|-----------:|
| 1 | 12220 | 12220 | 1.00× |
| 8 | 63591 | 7949 | 1.54× |
| 35 | 245253 | 7007 | 1.74× |
| 64 | 442550 | 6915 | 1.77× |

CPU+SIM PASS（含扫线至 64）。

## E2/E3 WOTS leaf0（`wots_leaf0` · 128f）

| 对照 | tick | 相对 |
|------|-----:|------|
| 标量 device wots | 3365080 | 1× |
| 批调度 | **3322365** | **≈1.013×**（+1.27%） |

## 公平对照（2026-10-09 · vs OneShot）

| 路径 | AIV | tick | vs OneShot |
|------|----:|-----:|-----------:|
| `bridge_oneshot` 无拷贝×35 | **1** | **202421** | **Batch-SIM 最优** |
| `bridge_oneshot` Fast 拷贝 | 1 | 230304 | +13.8% |
| `bridge` PI batch=35 | 1 | 245375 | +21.2% |
| `bridge_process` Process | **9** | — | CPU PASS；SIM 自检红 |
| `fors_leaves_oneshot` | 1 | ~36.2万 | 优于 PI |
| `fors_leaves` PI batch | 1 | ~43.1万 | +19% vs OneShot |

→ **单核 Batch 最优 = N×OneShot 无拷贝（1 AIV）**；六参数统一 **batch=35**。  
详：[`qa/2026-10/2026-10-10-SLH-DSA-SHAKE六参数单核OneShot矩阵.md`](../../qa/2026-10/2026-10-10-SLH-DSA-SHAKE六参数单核OneShot矩阵.md)。

## P2a `bridge_oneshot_shard`（2026-10-19）

| 环境 | 结果 |
|------|------|
| CPU `batch=35` `MULTI_INST∈{1,5,7,40}` | **PASS** · `corePass` 全 1 |
| SIM 单核 oneshot `batch∈{1,5,7,35}` | **PASS** · tick/msg≈5.9k–6.6k（L≥5） |
| NPU 闸门 MI=1/5/7 | **PASS** · tip `4b86591c`+ |
| NPU lean 矩阵 | **真加速** · N=7 η≈4.48 · HashF/s≈1.61e6；见 qa NPU 篇 |
| 修复 | `WriteCorePassSlot32` + 禁 subBlock 误杀 + `kMaxCores=40` |

注意：`bridge_oneshot`+`MULTI_INST>1` 只采 core0 pass → **不能**当多核正确性证据。

## WOTS `wots_leaf0_shard`（2026-10-20）

| N | NPU ΣTD (µs) | η | leaf0/s |
|--:|-------------:|--:|--------:|
| 1 | 1755 | 1.00 | 570 |
| 5 | 365 | 4.81 | 2743 |
| 7 | 265 | 6.63 | 3777 |
| 35 | 114 | **15.45** | **8806** |

见 [`qa/2026-10/2026-10-20-WOTS-leaf0-分片多AIV-NPU.md`](../../qa/2026-10/2026-10-20-WOTS-leaf0-分片多AIV-NPU.md)。

## WOTS `wots_leaf0_shard_pk`（2026-10-20）· 两段 Host launch

| N | ΣTD (µs) | η | leaf0/s | vs chain Δ |
|--:|---------:|--:|--------:|-----------:|
| 1 | 1828 | 1.00 | 547 | +72 |
| 5 | 407 | 4.49 | 2458 | +43 |
| 7 | 308 | 5.93 | 3246 | +42 |
| 35 | **134** | **13.67** | **7476** | +22 |

设备 SyncAll 不可用（硬 507015 / 软 MI>1 挂死）。开销隔离（MI=1）：软 SyncAll **+102 µs** vs Host 两段 **+34 µs** → **禁 SyncAll、用 Host**。见 [`qa/2026-10/2026-10-20-WOTS-SyncAll相对Host两段-开销隔离-NPU.md`](../../qa/2026-10/2026-10-20-WOTS-SyncAll相对Host两段-开销隔离-NPU.md) · [`qa/2026-10/2026-10-20-WOTS-leaf0-shard-PK两段launch-NPU.md`](../../qa/2026-10/2026-10-20-WOTS-leaf0-shard-PK两段launch-NPU.md)。

## XMSS auth `wots_xmss_auth_shard`（2026-10-20）· 154×leaf0

| N | ΣTD (µs) | η | %Sign |
|--:|---------:|--:|------:|
| 1 | 263232 | 1.00 | **64.6%** |
| 35 | **13925** | **18.9** | **3.4%** |

整签上界约 **−60%**（若接线）。见 [`qa/2026-10/2026-10-20-FIPS205-XMSS-auth-WOTS分片稀释.md`](../../qa/2026-10/2026-10-20-FIPS205-XMSS-auth-WOTS分片稀释.md)。

## HT `SLH_HT_D=22` × shard_pk（2026-10-20）· 含归约稀释

| N | ΣTD (µs) | η | %Sign |
|--:|---------:|--:|------:|
| 1 | 40079 | 1.00 | **9.84%** |
| 35 | **2607** | **15.37** | **0.64%** |

vs 仅 chain HT：N=35 +712 µs；整签上界仍 ~9%。见 [`qa/2026-10/2026-10-20-FIPS205-HT-shard-pk含归约稀释.md`](../../qa/2026-10/2026-10-20-FIPS205-HT-shard-pk含归约稀释.md)。

## FORS `fors_leaves_shard`（2026-10-20）

| N | NPU ΣTD (µs) | η | fors_batch/s |
|--:|-------------:|--:|-------------:|
| 1 | 211 | 1.00 | 4744 |
| 5 | 51.4 | 4.10 | 19463 |
| 7 | 40.1 | 5.26 | 24938 |
| 33 | 28.0 | **7.54** | **35765** |

CPU MI∈{1,5,7,33} 全绿。见 [`qa/2026-10/2026-10-20-FORS-leaves-分片多AIV-NPU.md`](../../qa/2026-10/2026-10-20-FORS-leaves-分片多AIV-NPU.md)。

## P2b `bridge_oneshot_mb`（2026-10-19）· **KILL**

| L | CPU | NPU ΣTD vs oneshot |
|--:|-----|-------------------:|
| 2 | PASS | **0.44×**（更慢） |
| 4 | PASS | **0.36×** |

见 [`qa/2026-10/2026-10-19-P2b-Keccak-SoA-MB.md`](../../qa/2026-10/2026-10-19-P2b-Keccak-SoA-MB.md)。

## E4 FORS leaves（`fors_leaves` · 128f k=33）

| 环境 | 结果 |
|------|------|
| CPU 128f / 128s | **PASS** |
| SIM batch | **PASS** · tick **430590** |
| SIM serial（对照） | **PASS** · tick **512645** |

| 路径 | tick | 相对 |
|------|-----:|------|
| `fors_leaves_serial` | 512645 | 1× |
| `fors_leaves` | **430590** | **≈1.191×**（省 **16.0%**） |

无长 chain → 摊销明显好于 WOTS。日志：`e4-fors-sim-clean.log` / `e4-fors-serial-sim-clean.log`。

## E5a sign_dispatch（预备 · 非 SIGN-VEC 关闭）

同核挂 WOTS leaf0 批 + FORS 叶子批（非完整 SignInternal）。

| 环境 | 结果 | tick |
|------|------|-----:|
| CPU | **PASS** | — |
| SIM | **PASS** | **3770669** |

≈ 3322365+430590；日志 `e5-sign-dispatch-sim.log`。全量 Sign 见设计笔记。

## E5a `sign_dispatch_shard`（2026-10-20 · 稀释）

| N | NPU ΣTD (µs) | η | %Sign（÷407195） |
|--:|-------------:|--:|-----------------:|
| 1 | 2070 | 1.00 | 0.51% |
| 5 | 430 | 4.81 | 0.11% |
| 7 | 315 | 6.56 | 0.08% |
| 35 | 115 | **18.06** | 0.03% |

单核包 ≪ 整签 → 见 [`qa/2026-10/2026-10-20-FIPS205-Sign热路径分片稀释.md`](../../qa/2026-10/2026-10-20-FIPS205-Sign热路径分片稀释.md)。

## 验证

```bash
cd ascendc-tests/probe-f205-slhdsa-shake-hash-batch
SLH_PROBE=fors_leaves SLH_PARAM=128f bash run.sh -r sim -v Ascend910B4
SLH_PROBE=sign_dispatch SLH_PARAM=128f bash run.sh -r sim -v Ascend910B4
```

## HT `wots_ht_d_shard`（2026-10-20 · d=22）

| N | ΣTD (µs) | η | %Sign |
|--:|---------:|--:|------:|
| 1 | 37624 | 1.00 | **9.24%** |
| 35 | 1895 | **19.85** | 0.47% |

见 [`qa/2026-10/2026-10-20-FIPS205-HT-WOTS分片稀释上界.md`](../../qa/2026-10/2026-10-20-FIPS205-HT-WOTS分片稀释上界.md)。

