> **作废对照（2026-11-02）**：本篇 HiDevLab 机为 **910B2**；µs **不入**性能表。政策与重测见 [`2026-11-02-HiDevLab-910B2实测作废与910B3重测准备.md`](2026-11-02-HiDevLab-910B2实测作废与910B3重测准备.md)。

# 2026-11-01 · ML-KEM Cube KeyGen 满核 lean ΣTD（P2 · 910B2）

关键字：**§4 †** · Cube KeyGen · N=1/20 · **ΣTD** · Ascend**910B2** · 3/3 PASS

## 环境

- HiDevLab · **910B2** · `scripts/cannlab/kem_param_fullchip_multi_inst_taskdur.sh`
- `ROUTES=cube NS_CUBE="1 20" OP=keygen` · PARAM=512/768/1024
- 产物：`/workspace/user_data/kem_cube_kg_lean_20261101T1410Z/{512,768,1024}`
- 本地：`/opt/cursor/artifacts/kem-cube-kg-lean/`

## 结果（ΣTD 主口径 · 1-launch 满核模型）

| 参数 | N=1 ΣTD (µs) | N=20 ΣTD (µs) | η=ΣTD1/ΣTD20 | 满核 op/s（按 ΣTD） |
|-----:|-------------:|--------------:|-------------:|-------------------:|
| 512 | 262.325 | **304.526** | 0.861 | 65676 |
| 768 | 438.708 | **479.990** | 0.914 | 41668 |
| 1024 | 691.294 | **726.254** | 0.952 | 27539 |

正确性：6/6 PASS（每参数 N=1+20）。

## 与 `_910B3` §4 关系

- 主表 [`pqc_operators_perf_910B3.md`](../pqc_operators_perf_910B3.md) §4 平台标注为 **910B3**；本轮在 **910B2** 补 † 所指的 Cube KeyGen N=20 lean。
- **不直接覆盖** 910B3 单元格；† 脚注改为指向本篇。若需同 SoC 盖章，再上 910B3 重采。
