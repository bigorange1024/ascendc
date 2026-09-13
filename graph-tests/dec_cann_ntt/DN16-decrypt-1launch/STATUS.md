# DN16-decrypt-1launch · STATUS

> 日期：2026-09-13  
> 结论：**PASS** — cpu + `SIM_DIRECT=1` sim；`host_launch=1`；`m≡liboqs` PKE Decrypt max=0

| 项 | 值 |
|----|-----|
| Kernel | `dn16_decrypt_fused_custom` |
| Host launch | **1** |
| I/O | in: `dk_pke\|c` + LUT/ws；out: `m` |
| 反卡死 | flag∈{1,3}；禁 SoftSync；SyncAll 仅 prep 后（Wait 环外） |
| 对拍 | liboqs PKE Decrypt；max=0（cpu+SIM） |
| 证据 | cpu wall≈0.83s；SIM wall≈95s；TRACE PREP→NTT→INTT→EXTRACT |

```bash
bash run.sh -r cpu -v Ascend910B4
SIM_DIRECT=1 bash run.sh -r sim -v Ascend910B4
```
