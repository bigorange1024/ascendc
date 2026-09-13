# KK07-kem-keygen-1launch · STATUS

> 日期：2026-09-13（过夜战役）  
> 结论：**PASS** — Alg.19 KEM.KeyGen；Host launch=1；cpu+SIM；ek/dk_kem≡liboqs max=0

| 项 | 值 |
|----|-----|
| Kernel | `kk_fused_1` |
| Host launch | **1** |
| I/O | in: `d`（SEED_D）+ LUT；out: `ek_kem\|dk_kem` |
| 共享积木 | 同树 `KG16-pke-keygen-1launch`（prep/compute）+ `kem_tail_device` |
| 反卡死 | 禁 SoftSync；SyncAll 在 Wait 环外；禁 Host mid-sync；flag 对齐 EN16/KG16 |
| 全设备 | 采样/SHAKE/NTT/编码/H(ek)/z 均在设备 |
| cpu | **PASS** ek/dk_kem max_abs=0；wall≈3.7s |
| SIM | **PASS** Total tick=1222494；wall≈286s；max_abs=0 |

## 硬门槛（战役）

1. 反卡死：禁 SoftSync；CrossCore 已验证 flag；SyncAll 不在 Wait 环内 ✓  
2. 全设备算法；Host 只 H2D 启动输入 + D2H 最终输出 + LUT ✓  
3. 启动时输入齐；禁止中途喂 Â/ŝ/ê/t̂ ✓  
4. Host launch = 1 ✓  
5. liboqs max=0 ✓  
6. `SIM_DIRECT=1 bash run.sh -r sim -v Ascend910B4` ✓

```bash
bash run.sh -r cpu -v Ascend910B4
SIM_DIRECT=1 bash run.sh -r sim -v Ascend910B4
```

SIM 若遇 deep-path `.o.d` 缺失：`run.sh` 已在 cmake 后 `mkdir` `{aic,aiv,preprocess,device}_obj` 嵌套目录（同 KG16）。
