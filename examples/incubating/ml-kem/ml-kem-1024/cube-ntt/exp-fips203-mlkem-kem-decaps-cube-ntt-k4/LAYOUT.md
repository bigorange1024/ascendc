# LAYOUT — DP07-decaps-1launch

## Host（1 launch）

```
Load dk_kem[3168], c[1568], Encrypt LUT, Decrypt LUT → GM
    │
    ▼
ACLRT_LAUNCH(dp07_decaps_fused_1)   ← 唯一设备核
    │
    ▼
aclrtSynchronizeStream
    │
    ▼
D2H：K[32]（可选 c'）
```

## Device（同核串行）

| 段 | 角色 | 动作 |
|----|------|------|
| D | ALL | Decrypt：prep → SyncAll → NTT/INTT CrossCore(1/3) → m' |
| D→G | ALL | SyncAll（Decrypt CrossCore 与 ReEnc 之间） |
| G | AIV0 | G(m'‖h)→(K'‖r')；DecodeEk→t̂/ρ；SampleNTT+CBD |
| G | ALL | SyncAll |
| E | ALL | Re-Encrypt compute → c'（μ←m'） |
| E→FO | ALL | SyncAll |
| FO | AIV0 | equal(c,c')? K' : J(z‖c) → K |

## Flag

- Decrypt / ReEnc CrossCore 均用 `1`/`3`（段间 SyncAll 后复用）
- 禁 `5`/`7`；禁 SoftSync；禁 Wait 环内 SyncAll
