# STATUS — probe-f204-aiv-ntt-sign-device

| 项 | 值 |
|----|-----|
| capability | `C-DSA87-SIGN-INTERNAL` · S4+ Gather fwd **+ Gather-INTT 融 f** · **Wire V2 INTT-exit fuse** |
| Launch | **1** · `AIV_ONLY` · `blockDim=1` · GM path |
| `SIGN_NTT` | 默认 **`aiv`**（Gather fwd + Gather-INTT）；`scalar`=S3 对照 |
| 算术 | **V2**：INTT 入口 PreReduce32（矩阵累加）；INTT 出口 UB 驻留融 Decompose / Add·Sub·Reduce32；ChkNorm/PackW1/MakeHint **标量**（禁独立 RoundTrip） |
| Host CPU | **PASS**（ACVP tg12 tcId=166 · sig 4627B · Wire V2 2026-09-29） |
| SIM | **PASS** · Total tick **6550017**（同向量 · wall ≈1117s · 2026-09-29） |
| vs Wire V1 | tick 6637690 → **6550017**（≈**−1.3%**） |
| vs S4+（嵌前） | tick 6710050 → **6550017**（≈−2.4%） |
| vs S3 scalar | tick 7717167 → **6550017**（≈−15.1%） |
| 缺口 | **点积仍标量**（V2-B/V2-A REJECT）；独立 Poly* RoundTrip **REJECT**（e2e 曾 +6%） |
| 升 Γ | 否 |
| 对照 | KeyGen 维持 Wire V1 SIM **4406339**（出口 Power2Round 融 REJECT） |
| **NPU** | **PASS** · ACVP tg12 tcId=166 · lean ΣTD：**aiv 3113.700 µs** / **scalar 3595.520 µs**（scalar/aiv≈**1.155×** · Ascend910B3 · stamp `dsa87_scalar_vector_npu_20260929T092557Z`；早先仅向量 stamp `…083344Z` Sign **3119.080 µs**） |

## S4+ / Wire 嵌法

- 同探针 `SIGN_NTT=aiv|scalar` 编译开关（利于 A/B）
- vendored：`vendor/aiv_ntt/` ← author fwd + `intt-gather` INTT 表（`intt_tables.hpp`）
- `MlDsaAivNttFwd`：单 TPipe Init fwd+intt 表；`NttInPlace`→Gather；`InvNttToMont`→Gather-INTT（末层融 f=41978）
- Wire V1：`InttPolyPreReduce32` → `MlDsaReduce32`×2（128）再 INTT
- Wire V2（本波）：
  - `InttPreReduce32CaddqDecompose`：Â·ẑ 累加后 INTT 出口融 Caddq+Decompose → w1/w0
  - `InttAddReduce32`：z ← Reduce32(y+InvNTT(ĉ⊙ŝ1))
  - `InttSubFromReduce32`：w0 ← Reduce32(w0−InvNTT(ĉ⊙ŝ2))
  - `InttPostReduce32`：ct0 路径出口 Reduce32
  - ChkNorm / PackW1 / MakeHint：栈标量（微探针 ADOPT ≠ e2e RoundTrip）

## SIM 笔记

- 首版 GM scratch 每 poly DataCopy → **3600s 超时**（rc=124）
- 改 UB `SetValue`/`GetValue` 后 PASS；INTT 同路径
- 独立 Poly* RoundTrip 嵌法曾 tick **7057011**（+6.3% vs Wire V1）→ 回退；改为 INTT 出口融合
- `run.sh`：sim 路径若环境残留 BUDGET&lt;1800 则抬到 1800

- 2026-09-29：**NPU 上板** Wire V2 ACVP+msprof PASS（3119.080 µs）

更新：2026-10-07
- 2026-10-07：HiDevLab NPU 正确性复跑 **PASS**（host wall_sec **2.868**；非 lean ΣTD）
