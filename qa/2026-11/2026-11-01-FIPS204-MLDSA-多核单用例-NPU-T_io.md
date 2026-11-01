> **作废对照（2026-11-02）**：本篇 HiDevLab 机为 **910B2**；µs **不入**性能表。政策与重测见 [`2026-11-02-HiDevLab-910B2实测作废与910B3重测准备.md`](2026-11-02-HiDevLab-910B2实测作废与910B3重测准备.md)。

# 2026-11-01 · FIPS204 ML-DSA 多核单用例分片 · HiDevLab NPU T_io

关键字：**dsa-shard** · **T_io** · Ascend**910B2** · **18/18 PASS** · KeyGen **1.36–2.48×**

## 环境

- HiDevLab · `hidevlab-npu` · CANN 9.1.0 · **910B2** · `ASCEND_DEVICE_ID=0`
- 脚本：`scripts/hidevlab/mldsa_shard_single_inst_npu.sh`
- `SKIP_LEAN=1`（本轮只采正确性 + T_io；未跑 msprof ΣTD）
- 产物：`/workspace/user_data/mldsa_shard_si_20261101T122400Z`

## 档位

| 算子 | 分片 flag | N |
|------|-----------|--:|
| KeyGen | `POLY_SHARD=1 PREP_SHARD=1` | 16 |
| Sign | `DSA_SIGN_A_SHARD=1` | 16 |
| Verify | `DSA_VERIFY_A_SHARD=1` | 16 |

对照：同树 flags=0 · `MULTI_INST=1`。

## 结果（T_io µs · pass=18 fail=0）

| ps | op | base N=1 | shard@16 | η |
|---:|----|--------:|---------:|--:|
| 44 | KeyGen | 1294 | 950 | **1.36×** |
| 65 | KeyGen | 1875 | 955 | **1.96×** |
| 87 | KeyGen | 2680 | 1079 | **2.48×** |
| 44 | Sign | 3705 | 2835 | **1.31×** |
| 65 | Sign | 2599 | 2130 | **1.22×** |
| 87 | Sign | 3586 | 2644 | **1.36×** |
| 44 | Verify | 1483 | 1302 | **1.14×** |
| 65 | Verify | 2107 | 1684 | **1.25×** |
| 87 | Verify | 2905 | 2021 | **1.44×** |

TSV：`/opt/cursor/artifacts/mldsa-ashard-npu/results.tsv`

## 对照 SIM（2026-10-29）

| 算子 | SIM | NPU T_io（本轮） |
|------|----:|----------------:|
| KeyGen | 2.57 / 3.46 / 4.24× | **1.36 / 1.96 / 2.48×** |
| Sign | ~1.28–1.43× | **1.22–1.36×** |
| Verify | ~1.29–1.47× | **1.14–1.44×** |

## 结论

| 判断 | 内容 |
|------|------|
| 正确性 | **成立**（9 树 × base+@16） |
| 实机性能 | **正收益成立**；KeyGen 最大（87@16 **2.48×**），Sign/Verify 中等 |
| vs KEM Â | 同机同日 KEM Â 仅 **~1.0–1.17×**；DSA 分片在 910B2 上更值得默认考虑 |
| vs SIM | NPU 低于 SIM（launch/sync），但 KeyGen 仍清晰加速 |

## 未做 / 已补

- ~~msprof lean ΣTD（`SKIP_LEAN=0`）~~ → 同日补采见 [`2026-11-01-FIPS204-MLDSA-多核单用例-NPU-lean-ΣTD.md`](2026-11-01-FIPS204-MLDSA-多核单用例-NPU-lean-ΣTD.md)（KeyGen ΣTD **2.85–4.64×**）
- 其它 N（4/8）扫点
