> **作废对照（2026-11-02）**：本篇 HiDevLab 机为 **910B2**；µs **不入**性能表。政策与重测见 [`2026-11-02-HiDevLab-910B2实测作废与910B3重测准备.md`](2026-11-02-HiDevLab-910B2实测作废与910B3重测准备.md)。

# 2026-11-01 · FIPS204 ML-DSA 多核单用例分片 · HiDevLab NPU lean ΣTD

关键字：**dsa-shard** · **lean ΣTD** · Ascend**910B2** · **18/18 PASS** · KeyGen ΣTD **2.85–4.64×**

承接同日 [`2026-11-01-FIPS204-MLDSA-多核单用例-NPU-T_io.md`](2026-11-01-FIPS204-MLDSA-多核单用例-NPU-T_io.md)（主口径 T_io）；本篇补 **msprof lean ΣTD** 旁注。

## 环境

- HiDevLab · `hidevlab-npu` · CANN 9.1.0 · **910B2** · `ASCEND_DEVICE_ID=0`
- 脚本：`scripts/hidevlab/mldsa_shard_single_inst_npu.sh`（`SKIP_LEAN=0`）
- 修复：msprof 重跑须 `LD_LIBRARY_PATH=…/out/lib`（否则缺 `libascendc_kernels_npu.so`，ΣTD=NA）
- 产物：`/workspace/user_data/mldsa_shard_si_lean_20261101T1303Z`
- 本地：`/opt/cursor/artifacts/mldsa-ashard-npu-lean/`

## 档位

与 T_io 篇相同：KeyGen `POLY+PREP@16` · Sign/Verify `A_SHARD@16` · 对照 flags=0 `N=1`。

## 结果（18/18 PASS）

η_Tio = T_io(base)/T_io(shard)；η_ΣTD = ΣTD(base)/ΣTD(shard)。按仓规：**base（1-launch）主读 ΣTD**；**shard（多-launch）对外主栏应是 `T_pipe`**（本轮未接/未采，T_io 仅旁注）；ΣTD 在多-launch 上只作设备分解。

| ps | op | T_io base→shard | η_Tio | ΣTD base→shard (µs) | η_ΣTD |
|---:|----|----------------:|------:|--------------------:|------:|
| 44 | KeyGen | 1271 → 857 | **1.48×** | 762.9 → 267.6 | **2.85×** |
| 65 | KeyGen | 1888 → 957 | **1.97×** | 1330.3 → 357.0 | **3.73×** |
| 87 | KeyGen | 2686 → 1049 | **2.56×** | 2147.6 → 463.2 | **4.64×** |
| 44 | Sign | 3695 → 2901 | **1.27×** | 3187.3 → 2286.4 | **1.39×** |
| 65 | Sign | 2600 → 2125 | **1.22×** | 2071.0 → 1571.7 | **1.32×** |
| 87 | Sign | 3569 → 2664 | **1.34×** | 3058.3 → 2107.6 | **1.45×** |
| 44 | Verify | 1587 → 1261 | **1.26×** | 979.1 → 728.8 | **1.34×** |
| 65 | Verify | 2132 → 1658 | **1.29×** | 1611.0 → 1113.5 | **1.45×** |
| 87 | Verify | 2906 → 2032 | **1.43×** | 2387.7 → 1462.1 | **1.63×** |

## 对照

| 算子 | SIM（10-29） | NPU η_Tio | NPU η_ΣTD |
|------|-------------:|----------:|----------:|
| KeyGen | 2.57 / 3.46 / 4.24× | 1.48 / 1.97 / 2.56× | **2.85 / 3.73 / 4.64×** |
| Sign | ~1.28–1.43× | 1.22–1.34× | **1.32–1.45×** |
| Verify | ~1.29–1.47× | 1.26–1.43× | **1.34–1.63×** |

## 结论

| 判断 | 内容 |
|------|------|
| 正确性 | 成立（lean 路径再跑 18/18） |
| 设备侧 | KeyGen ΣTD 倍率接近 / 略超 SIM；Sign/Verify ΣTD 亦略高于 T_io |
| Host 开销 | η_ΣTD ≫ η_Tio（尤其 KeyGen）——分片收益主要在设备；T_io 被 multi-launch/sync 吃掉一截 |
| 口径 | base→ΣTD；shard→应采 **`T_pipe`**（待补）；本轮 ΣTD 解释设备侧分片本身 |

## 未做

- shard@16 的 **`T_pipe`**（9 点；见 `qa/TODO.md` 待测缺口 P0）
- 其它 N（4/8）扫点（可选）
