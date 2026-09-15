# kg_cann_ntt — PKE/KEM KeyGen · cann-ntt · 1-launch

> **角色**：**FIXED**（2026-09-13 过夜；cpu+`SIM_DIRECT=1`）。对照 `EN16/EP07` MIX 反卡死定式。  
> **旧树**：`../history/kg_related/` = HISTORY（原 REFERENCE）（多 launch / Host mid-sync，**不得**当作终态照搬）。

| 刀 | 算法 | 目录 | 目标 | 状态 |
|----|------|------|------|------|
| KG16 | Alg.13 PKE.KeyGen | [`KG16-pke-keygen-1launch/`](KG16-pke-keygen-1launch/) | `d[32]` → `ek_pke\|dk_pke`；launch=1；SIM≡liboqs | **FIXED** cpu+SIM；tick=1026132 · wall≈165s — [`STATUS`](KG16-pke-keygen-1launch/STATUS.md) |
| KK07 | Alg.16 KeyGen_internal | [`KK07-kem-keygen-1launch/`](KK07-kem-keygen-1launch/) | `d‖z[64]` → `ek_kem\|dk_kem`；launch=1；SIM≡liboqs | **FIXED** cpu+SIM；tick=1207411 · wall≈230s — [`STATUS`](KK07-kem-keygen-1launch/STATUS.md) |

过夜战役总纲：[`../history/campaigns/CAMPAIGN-kg-dec-1launch-overnight.md`](../history/campaigns/CAMPAIGN-kg-dec-1launch-overnight.md) · 板：`/opt/cursor/artifacts/kg-dec-1launch-overnight/BOARD.md`

## Vendor

- [`vendor/f203/`](vendor/f203/README.md) — F203 prep 头（ALG7/Â/se/CBD），供 KG16/KK07 本地编译，不依赖仓库根 `ascendc-tests/`。
