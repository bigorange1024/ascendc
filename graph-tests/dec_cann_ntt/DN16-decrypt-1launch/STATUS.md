# DN16-decrypt-1launch · STATUS

> 日期：2026-09-13（过夜战役）  
> 结论：**PASS** — Alg.15 Decrypt；Host launch=1；cpu+SIM；`m≡liboqs max=0`

## 外形

| 项 | 值 |
|----|-----|
| Kernel | `dn16_decrypt_fused_custom` |
| Host launch | **1** |
| I/O | in: `dk_pke\|c` + LUT/ws；out: `m[32]` |
| 反卡死 | CrossCore flag∈{1,3}；禁 SoftSync；SyncAll 仅 prep 后（Wait 环外） |
| 来源 | REFERENCE `dec_related/RB-D09-decrypt-1launch` 迁入改名（非照抄多 launch） |

## 门禁

| 模式 | 结果 | 证据 |
|------|------|------|
| cpu | **PASS** m max_abs=0；PASS_SYNC | `/opt/cursor/artifacts/kg-dec-1launch-overnight/dn16-cpu2.log` |
| SIM_DIRECT | **PASS** m max_abs=0；Total tick=624698；wall≈95s | `/opt/cursor/artifacts/kg-dec-1launch-overnight/dn16-sim3.log` |

```bash
bash run.sh -r cpu -v Ascend910B4
SIM_DIRECT=1 bash run.sh -r sim -v Ascend910B4
```
