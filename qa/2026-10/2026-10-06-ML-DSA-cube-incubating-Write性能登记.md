# 2026-10-06 — ML-DSA cube incubating Write 性能登记 · TODO 刷新 · 性能表迁档

关键字：**pqc_operators_perf** · TODO 刷新 · T7 cube incubating Stop · active_metrics 归档 · **不用了**

## 做了

- 新建现行唯一性能表 [`../pqc_operators_perf_910B3.md`](../pqc_operators_perf_910B3.md)；旧 [`active_metrics_summary`](../../docs/history/notes/qa-active-metrics-summary-2026-10.md) 迁出 `qa/` → `docs/history/notes/`（**不再维护**）
- 刷新 [`../TODO.md`](../TODO.md)：T7/T23/T22/打开项总述对齐 2026-10-06；关闭项补 **T7-cube-inc** / **T22-archive**
- 对照笔记 [`../../docs/notes/F204-ML-DSA-cube-vs-aiv-SIM-tick对照.md`](../../docs/notes/F204-ML-DSA-cube-vs-aiv-SIM-tick对照.md)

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

## 未做

- 未采 NPU（B3b 仍 NA）
- 未晋级 cube stable

## TODO 清理（同日追加）

用户确认「待定 / 待开工 / 可选」类不再做：关闭 **T2a / T3 / T4 / T12 / T2-npu-link / T10 / T13d / T13e / T13f**。详见 [`../TODO.md`](../TODO.md)。
