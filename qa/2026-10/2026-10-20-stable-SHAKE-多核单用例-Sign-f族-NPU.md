# 2026-10-20 · stable SHAKE Sign V2（SLH_SIGN_AUTH_SHARD）· NPU lean

## 两版对照

| 版 | 开关 | 考量 |
|----|------|------|
| V1 吞吐 | `MULTI_INST×BATCH_INST` 每核完整签 | ops/s |
| V2 延迟 | `SLH_SIGN_AUTH_SHARD=1` 单槽跨核分片 | 单次 ΣTD↓ |

禁设备 SyncAll；屏障 = Host `aclrtSynchronizeStream`。

## stable-128f Sign V2（910B3 · tip 47cf5341 + 本轮 state 布局修复）

stamp `stable_sign_auth_shard_128f_npu_20261020T104107Z`（tip 含晋级；state@kMaxN 修复在后续 tip，128f 行为不变）

| tag | N | corr | ΣTD (µs) | η | Δ vs baseline ON |
|-----|--:|------|---------:|--:|-----------------:|
| baseline（WOTS_PK_BATCH=ON） | 1 | PASS | 351798 | 1.00 | 0 |
| shard | 1 | PASS | 393533 | 1.00 | +11.9%（Host 环开销） |
| shard | 5 | PASS | 138779 | 2.84 | −60.6% |
| shard | 7 | PASS | 120546 | 3.26 | −65.7% |
| shard | 35 | PASS | **84341** | 4.67 | **−76.0%** |

与 incubating 晋级前 N35≈84407 µs 一致。

## CPU 冒烟（本轮）

| 参数 | N=5 AUTH_SHARD | 结果 |
|------|----------------|------|
| 128f | d=22 launches=45 | PASS |
| 192f | d=22 | PASS（修 state：iTree 改 @kMaxN，旧@16 踩 n=24） |
| 256f | d=17 launches=35 · kMaxSig=86016 | PASS |

## 待采

- 192f / 256f NPU lean ΣTD
- KeyGen / Verify V2 · s 族（大 workspace）
