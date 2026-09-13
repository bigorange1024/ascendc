# KG16-pke-keygen-1launch · STATUS

> 日期：2026-09-13（过夜）  
> 结论：**PASS** — Alg.13 PKE.KeyGen；Host launch=1；cpu+SIM；ek/dk≡liboqs max=0

| 项 | 值 |
|----|-----|
| Kernel | `kg_fused_1` |
| Host launch | **1** |
| I/O | in: `d` + LUT；out: `ek_pke\|dk_pke` |
| 反卡死 | 对齐 EN16 MIX；禁 SoftSync / Host mid-sync |
| cpu | **PASS** ek/dk max_abs=0 |
| SIM | **PASS** Total tick=1053934；wall≈206s；max_abs=0 |

```bash
bash run.sh -r cpu -v Ascend910B4
# SIM 若遇 deep-path .o.d 缺失：先 mkdir CMakeFiles/{aic,aiv}_obj.dir/workspace/... 再 cmake --build -j1
SIM_DIRECT=1 bash run.sh -r sim -v Ascend910B4
```
