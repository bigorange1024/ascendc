# DP07-decaps-1launch · STATUS

> 日期：2026-09-13（过夜战役）  
> 结论：**PASS** — Alg.21 KEM.Decaps；Host launch=1；cpu + `SIM_DIRECT=1` sim；`K≡liboqs` Decaps max=0

## 外形

| 项 | 值 |
|----|-----|
| Kernel | `dp07_decaps_fused_1` |
| Host launch | **1**（`host_launch_count=1`） |
| I/O | in: `dk_kem[3168]\|c[1568]` + Encrypt LUT + Decrypt LUT；out: `K[32]` |
| 设备 | Decrypt(DN16 拓扑) → SyncAll → G(m'‖h)+DecodeEk+Prep → SyncAll → ReEnc(EN16/EP07 compute) → SyncAll → FO(c≟c'?K':J(z‖c)) |
| 反卡死 | Decrypt CrossCore flag∈{1,3}；ReEnc 复用 EN16 flag∈{1,2,3}；禁 SoftSync / 5/7；`SyncAll` 仅 Wait 环外；禁 Host mid-sync |
| 来源 | 积木：`dec_inc/*`（DN16）+ `enc_*_phase`（EP07）+ 自研 G/FO 段；**非** EP07 Encaps 整树拷贝 |

## 门禁

| 模式 | 结果 | 证据 |
|------|------|------|
| cpu | **PASS** K max=0；host_launch=1；wall≈2.71s | `/opt/cursor/artifacts/kg-dec-1launch-overnight/dp07-cpu-v2.log` |
| SIM_DIRECT | **PASS** K max=0；Total tick=1746262；wall≈416.7s；用例根无 stray dump | `/opt/cursor/artifacts/kg-dec-1launch-overnight/dp07-sim-v2.log` |

```bash
bash run.sh -r cpu -v Ascend910B4
SIM_DIRECT=1 bash run.sh -r sim -v Ascend910B4
```
