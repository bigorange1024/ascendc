# 2026-10-20 · stable SHAKE 多核单用例（V2）· NPU ΣTD 全矩阵

两版：V1=`MULTI_INST×BATCH` 吞吐；V2=`SLH_*_SHARD` 单槽跨核（禁 SyncAll）。SOC=Ascend910B3。

SHAKE **6 参数 × KeyGen/Sign/Verify = 18 格** 全 PASS。

## Sign V2 · `SLH_SIGN_AUTH_SHARD` · @N35

| 参数 | ON baseline (µs) | V2 N35 (µs) | η(N1/N35) | Δ vs ON |
|------|-----------------:|------------:|----------:|--------:|
| 128f | 351798 | **84341** | 4.67 | **−76.0%** |
| 192f | 647239 | **203338** | 3.39 | **−68.6%** |
| 256f | 1364817 | **364119** | 4.07 | **−73.3%** |
| 128s | 7233129 | **990635** | 8.47 | **−86.3%** |
| 192s | 14383327 | **3947762** | 3.85 | **−72.6%** |
| 256s | 13120984 | **5034487** | 2.78 | **−61.6%** |

## KeyGen V2 · `SLH_KEYGEN_LEAF_SHARD` · @N35

| 参数 | ON (µs) | V2 N35 (µs) | η | Δ vs ON |
|------|--------:|------------:|--:|--------:|
| 128f | 14518 | **746** | 22.1 | **−94.9%** |
| 192f | 24719 | **1509** | 17.4 | **−93.9%** |
| 256f | 67690 | **3727** | 19.8 | **−94.5%** |
| 128s | 929509 | **45788** | 22.6 | **−95.1%** |
| 192s | 1579703 | **91162** | 17.4 | **−94.2%** |
| 256s | 1082591 | **57495** | 19.7 | **−94.7%** |

## Verify V2 · `SLH_VERIFY_WOTS_SHARD` · @N35

| 参数 | ON (µs) | V2 N35 (µs) | η | Δ vs ON |
|------|--------:|------------:|--:|--------:|
| 128f | 22254 | **3604** | 6.88 | **−83.8%** |
| 192f | 35714 | **5558** | 6.96 | **−84.4%** |
| 256f | 38096 | **6038** | 7.06 | **−84.2%** |
| 128s | 7850 | **1765** | 4.91 | **−77.5%** |
| 192s | 11916 | **2657** | 4.85 | **−77.7%** |
| 256s | 18827 | **3753** | 5.60 | **−80.1%** |

## 读数要点

- V2 相对单核 ON：KeyGen 降幅最大（约 −94%~−95%）；Sign −62%~−86%；Verify −78%~−84%。
- shard N1 相对 baseline 常有 +0%~+16% Host 多 launch 开销；N≥5 起净收益。
- s 族 Sign/KeyGen GM workspace ≈0.5–0.8MiB（`kMaxSig` 抬高）；Verify 仅 len×32 链槽。

## 产物

| 族 | 远端 OUT |
|----|----------|
| Sign s | `user_data/stable_sign_auth_shard_{128,192,256}s_npu_*` |
| KeyGen s | `user_data/stable_keygen_leaf_shard_{128,192,256}s_npu_*` tip=`6ac4aca5` |
| Verify s | `user_data/stable_verify_wots_shard_{128,192,256}s_npu_*` tip=`6ac4aca5` |
| 链 | `jobs/s_kg_vf_v2_20261020_120412` STATUS=DONE |

## CPU 冒烟

f 族 Sign/KeyGen/Verify V2 N=5 全 PASS。s 族叶数大，CPU 孪生过慢，改 NPU 采点（Sign/KeyGen/Verify s 全 PASS）。

姐妹表（SHA2）：`qa/2026-10/2026-10-20-stable-SHA2-多核单用例-全矩阵-NPU.md`

## tip

`6ac4aca5` feat(slh-dsa): SHAKE s-family KeyGen/Verify V2 leaf/WOTS shard

## 落点 · stable

已写入 `examples/stable/slh-dsa/shake/slh-dsa-shake-*/aiv/stable-fips205-slhdsa-{keygen,sign,verify}-aiv-*`（同树 dual-flag，默认 OFF）。主表表 C 指针：[`../pqc_operators_perf_910B3.md`](../pqc_operators_perf_910B3.md)。vs liboqs：[`2026-10-20-liboqs单线程ref-vs-NPU-V2.md`](2026-10-20-liboqs单线程ref-vs-NPU-V2.md)。
