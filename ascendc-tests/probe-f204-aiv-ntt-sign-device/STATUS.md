# STATUS — probe-f204-aiv-ntt-sign-device

| 项 | 值 |
|----|-----|
| capability | `C-DSA87-SIGN-INTERNAL` · S4+ Gather fwd **+ Gather-INTT 融 f** · **Wire V1 Reduce32** |
| Launch | **1** · `AIV_ONLY` · `blockDim=1` · GM path |
| `SIGN_NTT` | 默认 **`aiv`**（Gather fwd + Gather-INTT）；`scalar`=S3 对照 |
| 算术 | **V1**：INTT 入口 `InttPolyPreReduce32`（UB 向量 Reduce32）；点积仍标量 |
| Host CPU | **PASS**（ACVP tg12 tcId=166 · sig 4627B · Wire 后 2026-09-29 复测） |
| SIM | **PASS** · Total tick **6637690**（同向量 · wall ≈934s · 2026-09-29） |
| vs S4+（嵌前） | tick 6710050 → **6637690**（≈**−1.1%**） |
| vs S3 scalar | tick 7717167 → **6637690**（≈−14.0%） |
| 缺口 | **点积仍标量**（V2-B/V2-A REJECT） |
| 升 Γ | 否 |
| 对照 | KeyGen Wire V1 SIM **4406339** |

## S4+ 嵌法

- 同探针 `SIGN_NTT=aiv|scalar` 编译开关（利于 A/B）
- vendored：`vendor/aiv_ntt/` ← author fwd + `intt-gather` INTT 表（`intt_tables.hpp`）
- `MlDsaAivNttFwd`：单 TPipe Init fwd+intt 表；`NttInPlace`→Gather；`InvNttToMont`→Gather-INTT（末层融 f=41978）
- Wire V1：`InttPolyPreReduce32` → `MlDsaReduce32`×2（128）再 INTT

## SIM 笔记

- 首版 GM scratch 每 poly DataCopy → **3600s 超时**（rc=124）
- 改 UB `SetValue`/`GetValue` 后 PASS；INTT 同路径
- `run.sh`：sim 路径若环境残留 BUDGET&lt;1800 则抬到 1800

更新：2026-09-29
