# frozen-exp-mlkem-768-incubating — 原 ML-KEM-768（k=3）incubating 整包

**⛔ 已冻结（2026-09-16）** — 详见 [`FROZEN.md`](FROZEN.md)。  
**原路径**：`examples/incubating/ml-kem/ml-kem-768/`  
**参数组**：FIPS 203 **ML-KEM-768**（\(k=3\)）  
**冻结前阶段**：P3（W4 incubating + glue）曾 CPU/`SIM_DIRECT` 全绿；**NPU Encaps/Decaps 卡死风险未排除**  
**上级**：[../INDEX.md](../INDEX.md)  
**参数卡**：[docs/specs/fips203-mlkem768-parameter-card.md](../../../docs/specs/fips203-mlkem768-parameter-card.md)  
**探针树**：[ascendc-tests/history/ml-kem/ml-kem-768/](../../../ascendc-tests/history/ml-kem/ml-kem-768/)（探针树**未**随本包冻结）

| 硬门禁 | 说明 |
|--------|------|
| 活跃写码 | **禁止**以本包为模板或上机入口 |
| 历史查阅 | 可读各 exp `STATUS.md` / customspec；**禁止抄码出门** |

---

## 包内 exp（冻结前绿；仅作历史）

| P | W | 目录 | ID | customspec | CPU | SIM |
|---|---|------|----|------------|-----|-----|
| P3 | W4a | [exp-fips203-mlkem-pke-keygen-k3/](exp-fips203-mlkem-pke-keygen-k3/) | E13 | **有** | **PASS** | **PASS**（tick **373429**） |
| P3 | W4a | [exp-fips203-mlkem-pke-encrypt-k3/](exp-fips203-mlkem-pke-encrypt-k3/) | E14 | **有** | **PASS** | **PASS**（tick **507633**） |
| P3 | W4a | [exp-fips203-mlkem-pke-decrypt-k3/](exp-fips203-mlkem-pke-decrypt-k3/) | E15 | **有** | **PASS** | **PASS**（tick **222073**） |
| P3 | W4b | [exp-fips203-mlkem-kem-keygen-k3/](exp-fips203-mlkem-kem-keygen-k3/) | E19 | **有** | **PASS** | **PASS**（tick **510867**） |
| P3 | W4b | [exp-fips203-mlkem-kem-encaps-k3/](exp-fips203-mlkem-kem-encaps-k3/) | E20 | **有** | **PASS** | **PASS**（tick **590261**） |
| P3 | W4b | [exp-fips203-mlkem-kem-decaps-k3/](exp-fips203-mlkem-kem-decaps-k3/) | E21 | **有** | **PASS** | **PASS**（accept **820230**；reject **822500**） |
| P3 | W4b | [exp-fips203-mlkem-kem-decaps-ct-k3/](exp-fips203-mlkem-kem-decaps-ct-k3/) | E21ct | **有** | **PASS** | **PASS**（accept **826115**；reject **825836**） |
