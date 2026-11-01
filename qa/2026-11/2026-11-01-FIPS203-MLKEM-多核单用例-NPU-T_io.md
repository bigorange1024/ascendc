> **作废对照（2026-11-02）**：本篇 HiDevLab 机为 **910B2**；µs **不入**性能表。政策与重测见 [`2026-11-02-HiDevLab-910B2实测作废与910B3重测准备.md`](2026-11-02-HiDevLab-910B2实测作废与910B3重测准备.md)。

# 2026-11-01 · FIPS203 ML-KEM Â-shard · HiDevLab NPU T_io

关键字：**KEM_*_A_SHARD** · **T_io** · Ascend**910B2** · 正确性全绿 · 实机弱/零收益

## 环境

- HiDevLab · `hidevlab-npu` · CANN 9.1.0 · **910B2** · `ASCEND_DEVICE_ID=0`
- 脚本：`scripts/hidevlab/mlkem_ashard_npu_tio.sh`
- 产物：`/workspace/user_data/jobs/mlkem_ashard_20261101T115129Z`（Decaps）· `…T115828Z`（Encaps+KeyGen）

## 主口径

`[T_io] us=… launches=… syncs=… shard=… N=…`（输入已在 NPU → 标准输出 Host 可读；含 Host multi-launch 间 sync）。

## 结果（T_io µs · pass=1 全绿）

| 算子 | 参数 | base N=1 | 分片 | T_io | 倍率 |
|------|------|--------:|------|-----:|-----:|
| Decaps | 512 | 1229 | A@4 | 1244 | **0.99×** |
| Decaps | 768 | 1608 | A@9 | 1558 | **1.03×** |
| Decaps | 1024 | 2158 | A@16 | 1991 | **1.08×** |
| Encaps | 512 | 1034 | A@4 | 1027 | **1.01×** |
| Encaps | 768 | 1325 | A@9 | 1265 | **1.05×** |
| Encaps | 1024 | 1761 | A@16 | 1542 | **1.14×** |
| KeyGen | 512 | 769 | A@4 | 810 | **0.95×** |
| KeyGen | 768 | 1024 | A@9 | 995 | **1.03×** |
| KeyGen | 1024 | 1361 | A@16 | 1167 | **1.17×** |

TSV：`/opt/cursor/artifacts/mlkem-ashard-npu/all_tio.tsv`

## 对照 SIM（同日）

| 算子 | SIM 最优 | NPU T_io 最优 |
|------|--------:|-------------:|
| KeyGen | 1.20–1.59× | **0.95–1.17×** |
| Encaps | 1.12–1.34× | **1.01–1.14×** |
| Decaps | 1.08–1.25× | **0.99–1.08×** |

## 结论

| 判断 | 内容 |
|------|------|
| 正确性 | **成立**（三算子×三参数 base+最优档 liboqs PASS） |
| 实机性能 | **弱正收益或持平/略回退**；Host 3×launch+sync 吃掉大部分 Â 并行收益 |
| 与 SIM | SIM 高估；NPU 上 **1024 仍最好**（KeyGen 1.17× / Encaps 1.14× / Decaps 1.08×） |
| 产品含义 | 多核单用例 Â 分片在 **SIM 证明可行**；**910B2 上不宜默认开**（除非 NPU 侧再压 launch 开销） |

## 机上坑（已修）

- 缺 `libcrypto.so` 软链 / 无 `file(1)` → `ensure_host_arch_liboqs_refs.sh` 误判；已补 `readelf` 回退。
