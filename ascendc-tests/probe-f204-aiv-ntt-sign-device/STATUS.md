# STATUS — probe-f204-aiv-ntt-sign-device

| 项 | 值 |
|----|-----|
| capability | `C-DSA87-SIGN-INTERNAL` · S4 嵌 aiv-ntt（正向） |
| Launch | **1** · `AIV_ONLY` · `blockDim=1` · GM path |
| `SIGN_NTT` | 默认 **`aiv`**（Gather 正向）；`scalar`=S3 对照 |
| Host CPU | **PASS**（ACVP tg12 tcId=166 · sig 4627B · 2026-09-28） |
| SIM | **PASS** · Total tick **7446383**（同向量 · wall ≈1340s · SetValue 路径） |
| vs S3 | tick 7717167 → **7446383**（≈−3.5%）；wall 1074s→1340s（SIM 墙钟未降） |
| 缺口 | **INTT / 点积仍标量**（`C-DSA-AIV-NTT` author **无 INTT**） |
| 升 Γ | 否 |
| 对照 | KeyGen device SIM ≈ 4.85M tick |

## S4 嵌法（Approach A）

- 同探针 `SIGN_NTT=aiv|scalar` 编译开关（利于 A/B）
- vendored：`vendor/aiv_ntt/` ← `probe-f204-aiv-ntt-author`
- `MlDsaAivNttFwd`：同 launch Init roots/map；`NttInPlace` → Gather；`InvNttToMont` 仍标量

## SIM 笔记

- 首版 GM scratch 每 poly DataCopy → **3600s 超时**（rc=124）
- 改 UB `SetValue`/`GetValue` 后 PASS；tick 略降，墙钟仍高于标量（Gather+表载入开销）

更新：2026-09-28
