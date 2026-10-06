# F204 · ML-DSA cube-ntt vs aiv-ntt · 单用例 SIM Total tick 对照

**日期**：2026-10-06  
**口径**：同参数组 · 同 ACVP 向量族 · **1 用例 1 launch** · CAModel Total tick · cube **1 MIX=1 用例**  
**禁**：SIM tick 冒充 NPU µs；CPU twin wall 当吞吐。权威表：[`qa/active_metrics_summary.md`](../../qa/active_metrics_summary.md) **A3b**。

| 参数 | 算子 | aiv | cube Write | Δ tick | Δ% | cube 探针 |
|------|------|----:|-----------:|-------:|-----:|----------:|
| 44 | KeyGen | 1577075 | **1891996** | +314921 | +20.0% | 1929816 |
| 44 | Sign | 6732003 | **7472430** | +740427 | +11.0% | 7468511 |
| 44 | Verify accept | 2102017 | **2107661** | +5644 | +0.3% | 2106910 |
| 44 | Verify reject | 2320635 | **2329200** | +8565 | +0.4% | 2329598 |
| 65 | KeyGen | 2761251 | **3046128** | +284877 | +10.3% | 3045077 |
| 65 | Sign | 4465110 | **4181115** | −283995 | −6.4% | 4187034 |
| 65 | Verify accept | 3433926 | **2894607** | −539319 | −15.7% | 2897088 |
| 65 | Verify reject | 3123639 | **2527874** | −595765 | −19.1% | 2530317 |
| 87 | KeyGen | 4406339 | **4797697** | +391358 | +8.9% | 4796382 |
| 87 | Sign | 6550017 | **5019356** | −1530661 | −23.4% | 5013436 |
| 87 | Verify accept | 5061929 | **3547194** | −1514735 | −29.9% | 3548417 |
| 87 | Verify reject | 4981324 | **3485506** | −1495818 | −30.0% | 3488891 |

- **aiv**：`probe-f204-aiv-ntt-*-device-*`（A3a）  
- **cube Write**：`examples/incubating/.../cube-ntt/exp-*`（现行交付）  
- **cube 探针**：`probe-f204-cube-*-device-*`（旁证；与 Write 差 ≤2%）  
- Δ = cube Write − aiv

读数：驻留模型不含多用例摊 Cube；维数越大 Sign/Verify 越赚；KeyGen 全程略亏（pad16 + MIX SyncAll）。NPU 对照仍 NA（B3b）；禁止外推本表。计划见 [`F204-ML-DSA-cube-NPU真机矩阵计划-2026-10-08.md`](F204-ML-DSA-cube-NPU真机矩阵计划-2026-10-08.md)。
