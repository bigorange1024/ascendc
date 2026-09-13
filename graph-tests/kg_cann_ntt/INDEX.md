# kg_cann_ntt — PKE/KEM KeyGen · cann-ntt · 1-launch 战役

> **角色**：新交付候选（非 REFERENCE）。对照 `EN16/EP07` 的 MIX 反卡死定式。  
> **旧树**：`../kg_related/` = REFERENCE_BASELINE（多 launch / Host mid-sync，**不得**当作终态照搬）。

| 刀 | 算法 | 目录 | 目标 | 状态 |
|----|------|------|------|------|
| KG16 | Alg.13 PKE.KeyGen | [`KG16-pke-keygen-1launch/`](KG16-pke-keygen-1launch/) | seed `d` → `ek_pke\|dk_pke`；launch=1；SIM≡liboqs | **PASS** cpu+SIM；tick=1053934 — [`STATUS`](KG16-pke-keygen-1launch/STATUS.md) |
| KK07 | Alg.19 KEM.KeyGen | [`KK07-kem-keygen-1launch/`](KK07-kem-keygen-1launch/) | `d\|z` → `ek_kem\|dk_kem`；launch=1；SIM≡liboqs | **PASS** cpu+SIM；tick=1222309 — [`STATUS`](KK07-kem-keygen-1launch/STATUS.md) |

过夜战役总纲：[`../CAMPAIGN-kg-dec-1launch-overnight.md`](../CAMPAIGN-kg-dec-1launch-overnight.md)
