# STATUS — probe-f204-aiv-ntt-sign-device

| 项 | 值 |
|----|-----|
| capability | `C-DSA87-SIGN-INTERNAL` · S4+ Gather fwd **+ Gather-INTT 融 f** |
| Launch | **1** · `AIV_ONLY` · `blockDim=1` · GM path |
| `SIGN_NTT` | 默认 **`aiv`**（Gather fwd + Gather-INTT）；`scalar`=S3 对照 |
| Host CPU | **PASS**（ACVP tg12 tcId=166 · sig 4627B · 2026-09-28） |
| SIM | **PASS** · Total tick **6710050**（同向量 · wall ≈1154s） |
| vs S4 fwd-only | tick 7446383 → **6710050**（≈−9.9%） |
| vs S3 scalar | tick 7717167 → **6710050**（≈−13.0%） |
| 缺口 | **点积仍标量** |
| 升 Γ | 否 |
| 对照 | KeyGen Gather SIM **4668183**（历史标量 4850517） |

## S4+ 嵌法

- 同探针 `SIGN_NTT=aiv|scalar` 编译开关（利于 A/B）
- vendored：`vendor/aiv_ntt/` ← author fwd + `intt-gather` INTT 表（`intt_tables.hpp`）
- `MlDsaAivNttFwd`：单 TPipe Init fwd+intt 表；`NttInPlace`→Gather；`InvNttToMont`→Gather-INTT（末层融 f=41978）

## SIM 笔记

- 首版 GM scratch 每 poly DataCopy → **3600s 超时**（rc=124）
- 改 UB `SetValue`/`GetValue` 后 PASS；INTT 同路径
- `run.sh`：sim 路径若环境残留 BUDGET&lt;1800 则抬到 1800

更新：2026-09-28
