# T-MLDSA-87-KEYGEN · Probe — stable/incubating MULTI_INST NPU（2026-09-30）

**CT**：`T-MLDSA-87-KEYGEN` · `route=aiv-ntt` · retrospective  
**结论**：**PASS**（KeyGen mi=1/2/40 × stable+incubating；pk GM 落盘修复后）

## 现象（修前）

- NPU `MULTI_INST≥2`：`sk` 常对、`pk` 错；失败核恰好缺 **1×32B**（多为 ρ 全 0；偶发尾 32B）。
- `GetBlockIdx` 探针正确；unlink ub 同链 **未**消除。

## 根因 / 修复

- 标量 `__gm__ uint8` 写 pk 在多 AIV 下不可靠。
- tip `902e3908`：本地 `pkLocal` 拼包 + absorb → `MlDsaAivNttEngine::CopyWordsToGm`（UB→GM MTE3 `DataCopy`，长度 ≡0 mod 32）。

## 证据

| 项 | 值 |
|----|-----|
| 正确性 | stable+incubating KeyGen mi=1/2/40 **PASS**（`dsa87_keygen_datacopy_*`） |
| lean ΣTD | stable 2138.7 / 2151.9 µs（N=1/40）；ops/s 468 / 18588 |
| 台账 | `docs/history/notes/qa-active-metrics-summary-2026-10.md` **B3a** |
| API 索引 | `library/documents/CANN-AscendC算子开发接口参考-查阅索引.md` 2026-09-30 行 |

**不催升 Γ**（仍 retrospective）。
