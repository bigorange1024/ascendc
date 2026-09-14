# KG16-pke-keygen-1launch · STATUS

> 日期：2026-09-14（I/O 对齐 FIPS 203 Alg.13 / aiv AK-G）  
> 结论：**PASS** — Alg.13 K-PKE.KeyGen；Host launch=1；cpu+SIM；ek/dk≡liboqs max=0；禁设备 Derand

| 项 | 值 |
|----|-----|
| Kernel | `kg_fused_1` |
| Host launch | **1** |
| FIPS | **Alg.13** K-PKE.KeyGen |
| I/O | in: `d[32]` + LUT；out: `ek_pke[1568]\|dk_pke[1536]` |
| 禁令 | 设备内 SEED_D uint32 Derand；SoftSync；Host mid-sync |
| 对照 | aiv `AK-G-pke-keygen`（密码学 I/O 相同；LUT 可不同） |
| 反卡死 | 对齐 EN16 MIX |
| cpu | **PASS** ek/dk max_abs=0；wall≈2.8s |
| SIM | **PASS** Total tick=1026132；wall≈165s；max_abs=0 |

```bash
bash run.sh -r cpu -v Ascend910B4
SIM_DIRECT=1 bash run.sh -r sim -v Ascend910B4
```

日志：`/opt/cursor/artifacts/kg16_{cpu,sim}_iofix.log`
