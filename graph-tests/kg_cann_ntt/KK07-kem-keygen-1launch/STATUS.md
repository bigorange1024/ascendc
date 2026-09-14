# KK07-kem-keygen-1launch · STATUS

> 日期：2026-09-14（I/O 对齐 FIPS 203 Alg.16 / aiv AK-K）  
> 结论：**PASS** — Alg.16 KeyGen_internal；Host launch=1；cpu+SIM；ek_kem/dk_kem≡liboqs max=0；禁设备 DerandZ

| 项 | 值 |
|----|-----|
| Kernel | `kk_fused_1` |
| Host launch | **1** |
| FIPS | **Alg.16** ML-KEM.KeyGen_internal（非 Alg.19 随机包装） |
| I/O | in: `d\|z[64]` + LUT；out: `ek_kem[1568]\|dk_kem[3168]` |
| 共享积木 | 同树 `KG16` prep/compute + `kem_tail_device`（z 从输入） |
| 禁令 | 设备 `DerandZFromSeedD`；SEED_D uint32 入核；SoftSync；Host mid-sync |
| 对照 | aiv `AK-K-kem-keygen`（密码学 I/O 相同；LUT 可不同） |
| cpu | **PASS** ek_kem/dk_kem max_abs=0；wall≈2.8s |
| SIM | **PASS** Total tick=1207411；wall≈230s；max_abs=0 |

## 硬门槛

1. 反卡死：禁 SoftSync；SyncAll 在 Wait 环外 ✓  
2. 全设备算法；Host 只 H2D `dz`+LUT + D2H 最终输出 ✓  
3. Host launch = 1 ✓  
4. liboqs max=0 ✓  
5. `SIM_DIRECT=1 bash run.sh -r sim -v Ascend910B4` ✓  

```bash
bash run.sh -r cpu -v Ascend910B4
SIM_DIRECT=1 bash run.sh -r sim -v Ascend910B4
```

日志：`/opt/cursor/artifacts/kk07_{cpu,sim}_iofix.log`
