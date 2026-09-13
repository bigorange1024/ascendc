# LAYOUT — KK07-kem-keygen-1launch

## Host（1 launch）

```
Load seed_d[4B→32B垫] + M4_ntt + gammas + shake tiling
    │
    ▼
ACLRT_LAUNCH(kk_fused_1)   ← 唯一设备核
    │
    ▼
aclrtSynchronizeStream
    │
    ▼
D2H：ek[1568] · dk_kem[3168]（+ 诊断 ek_pke/dk_pke/h/z）
```

## Device（同核串行；复用 KG16）

| 段 | 角色 | 动作 |
|----|------|------|
| 0 | AIV0 | Prep：ρ←G(d)；Â←SampleNTT；ŝ/ê←CBD |
| 0b | ALL | `SyncAll()`（Wait 环外） |
| 1 | MIX | cann-ntt(ŝ) → SyncAll → cann-ntt(ê) → SyncAll → DotEncode→ek/dk_pke |
| 2 | AIV0 | kem_tail：H(ek)+z → 拼 `dk_kem` |

## I/O 契约

| 方向 | 对象 |
|------|------|
| in | `seed_d`（SEED_D Derand 入口）+ LUT |
| out | `ek_kem=ek_pke[1568]`；`dk_kem[3168]=dk_pke‖ek‖H(ek)‖z` |

`z = SHA3-256("exp-mlkem-f203-kem-k4:SEED_Z=<SEED_D>")`（与 `liboqs_kem_fixture` 一致）

## Flag / 反卡死

- CrossCore：cann-ntt 路径 flag ∈ {1,2,3}（与 EN16/KG16 同形）
- 禁 SoftSync；禁 GATE 4/8；禁 Wait 环内 SyncAll；禁 Host mid-sync
- kem_tail 无新 CrossCore
