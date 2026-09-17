# LAYOUT — KK07-kem-keygen-1launch（Alg.16 KeyGen_internal）

## Host（1 launch）

```
Load dz[64]=d‖z + M4_ntt + gammas + shake tiling
    │
    ▼
ACLRT_LAUNCH(kk_fused_1)   ← 唯一设备核
    │
    ▼
aclrtSynchronizeStream
    │
    ▼
D2H：ek_kem[1184] · dk_kem[2400]（+ 诊断 ek_pke/dk_pke/h/z）
```

## Device（同核串行；复用 KG16）

| 段 | 角色 | 动作 |
|----|------|------|
| 0 | AIV0 | Prep：ρ‖σ←G(d=dz[0:32])；Â←SampleNTT；ŝ/ê←CBD |
| 0b | ALL | `SyncAll()`（Wait 环外） |
| 1 | MIX | cube-ntt(ŝ) → SyncAll → cube-ntt(ê) → SyncAll → DotEncode→ek/dk_pke |
| 2 | AIV0 | kem_tail：H(ek)+z←dz[32:64] → 拼 `dk_kem` |

## I/O 契约（与 aiv AK-K 密码学面一致；LUT 可不同）

| 方向 | 对象 |
|------|------|
| in | `dz.bin` = `d[32]‖z[32]` + cube-ntt LUT |
| out | `ek_kem[1184]`；`dk_kem[2400]=dk_pke‖ek‖H(ek)‖z` |

**禁止**：设备内 `SEED_D`/`DerandZFromSeedD`；Host mid-sync；SoftSync。

Host 夹具可离线 `SEED_D→d/z` 写 `dz.bin`；该 Derand **不在**算子内。

## Flag / 反卡死

- CrossCore：cube-ntt 路径 flag ∈ {1,2,3}（与 EN16/KG16 同形）
- 禁 SoftSync；禁 GATE 4/8；禁 Wait 环内 SyncAll；禁 Host mid-sync
- kem_tail 无新 CrossCore
