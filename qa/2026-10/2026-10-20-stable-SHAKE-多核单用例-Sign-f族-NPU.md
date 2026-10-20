# 2026-10-20 · stable SHAKE Sign V2（SLH_SIGN_AUTH_SHARD）· NPU lean

## 两版对照

| 版 | 开关 | 考量 |
|----|------|------|
| V1 吞吐 | `MULTI_INST×BATCH_INST` 每核完整签 | ops/s |
| V2 延迟 | `SLH_SIGN_AUTH_SHARD=1` 单槽跨核分片 | 单次 ΣTD↓ |

禁设备 SyncAll；屏障 = Host `aclrtSynchronizeStream`。

## NPU ΣTD（Ascend910B3 · tip ca9b8030）

### 128f（stamp `…T104107Z`）

| N | mode | ΣTD (µs) | η | Δ vs ON |
|--:|------|---------:|--:|--------:|
| 1 | baseline ON | 351798 | — | 0 |
| 1 | shard | 393533 | 1.00 | +11.9% |
| 5 | shard | 138779 | 2.84 | −60.6% |
| 7 | shard | 120546 | 3.26 | −65.7% |
| **35** | shard | **84341** | **4.67** | **−76.0%** |

### 192f（stamp `…T104938Z`）

| N | mode | ΣTD (µs) | η | Δ vs ON |
|--:|------|---------:|--:|--------:|
| 1 | baseline ON | 647239 | — | 0 |
| 1 | shard | 688478 | 1.00 | +6.4% |
| 5 | shard | 292226 | 2.36 | −54.9% |
| 7 | shard | 262377 | 2.62 | −59.5% |
| **35** | shard | **203338** | **3.39** | **−68.6%** |

### 256f（stamp `…T105431Z`）

| N | mode | ΣTD (µs) | η | Δ vs ON |
|--:|------|---------:|--:|--------:|
| 1 | baseline ON | 1364817 | — | 0 |
| 1 | shard | 1481251 | 1.00 | +8.5% |
| 5 | shard | 570483 | 2.60 | −58.2% |
| 7 | shard | 501657 | 2.95 | −63.2% |
| **35** | shard | **364119** | **4.07** | **−73.3%** |

## CPU 冒烟

| 算子 | 参数 | N=5 shard | 结果 |
|------|------|-----------|------|
| Sign | 128f/192f/256f | AUTH_SHARD | PASS |
| KeyGen | 128f/192f/256f | LEAF_SHARD | PASS |
| Verify | 128f/192f/256f | WOTS_SHARD | PASS |
| Sign | 128s（workspace≈0.57MiB） | AUTH_SHARD | 跑中 |

## 开关

- Sign：`SLH_SIGN_AUTH_SHARD`
- KeyGen：`SLH_KEYGEN_LEAF_SHARD`
- Verify：`SLH_VERIFY_WOTS_SHARD`
