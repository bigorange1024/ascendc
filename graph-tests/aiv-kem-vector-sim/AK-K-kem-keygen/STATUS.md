# AK-K-kem-keygen · STATUS

> 日期：2026-09-13  
> 结论：**PASS** — cpu + `SIM_DIRECT=1` sim；`ek_kem`/`dk_kem`≡liboqs max=0

## 1. 形态

| 项 | 内容 |
|----|------|
| I/O | in: `d\|z[64]`+LUT；out: `ek_kem[1568]\|dk_kem[3168]` |
| DEVICE | Alg.13 PKE.KeyGen + H(ek)+装配 `dk_pke‖ek‖H‖z` |
| 权威 | `liboqs_kem_ref keygen`（SEED_D=20260619） |
| 形态 | `KERNEL_TYPE_AIV_ONLY`，blockDim=1，Host launch=1；禁 Cube/CrossCore |

## 2. 验收

| 模式 | exit | max diff | tick / wall |
|------|------|----------|-------------|
| CPU | 0 | **ek/dk max=0** | wall≈4.8s |
| SIM | 0 | **ek/dk max=0** | **Total tick = 1358318**；wall≈289s |

日志：`/opt/cursor/artifacts/ak-k-{cpu,sim}.log`
