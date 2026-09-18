# LAYOUT — KG16-pke-keygen-1launch（Alg.13 K-PKE.KeyGen）

## Host（1 launch）

```
Load d[32] + M4_ntt + gammas + shake tiling
    │
    ▼
ACLRT_LAUNCH(kg_fused_1)   ← 唯一设备核
    │
    ▼
aclrtSynchronizeStream
    │
    ▼
D2H：ek_pke[1184] · dk_pke[1152]
```

## Device（同核串行）

| 段 | 角色 | 动作 |
|----|------|------|
| 0 | AIV0 | Prep：ρ‖σ←G(d)；Â←SampleNTT(ρ)；ŝ/ê←CBD(PRF(σ)) |
| 0b | ALL | `SyncAll()`（Wait 环外） |
| 1 | MIX | cube-ntt(ŝ) → SyncAll → cube-ntt(ê) → SyncAll → DotEncode→ek/dk_pke |

## I/O 契约（与 aiv AK-G 密码学面一致；LUT 可不同）

| 方向 | 对象 |
|------|------|
| in | `d[32]` + cube-ntt LUT（`M4_ntt`/`gammas`/tiling） |
| out | `ek_pke[1184]`；`dk_pke[1152]` |

**禁止**：设备内 `SEED_D` uint32 Derand；Host mid-sync 中间态；SoftSync。

Host 夹具可离线 `SEED_D→d` 写 `input/d.bin`；该 Derand **不在**算子内。

## Flag / 反卡死

- CrossCore：cube-ntt 路径 flag ∈ {1,2,3}（与 EN16 同形）
- 禁 SoftSync；禁 GATE 4/8；禁 Wait 环内 SyncAll；禁 Host mid-sync
