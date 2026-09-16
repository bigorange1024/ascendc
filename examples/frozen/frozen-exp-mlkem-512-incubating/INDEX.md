# frozen-exp-mlkem-512-incubating — 原 ML-KEM-512（k=2）incubating 整包

**⛔ 已冻结（2026-09-16）** — 详见 [`FROZEN.md`](FROZEN.md)。  
**原路径**：`examples/incubating/ml-kem/ml-kem-512/`  
**参数组**：FIPS 203 **ML-KEM-512**（\(k=2\)）  
**冻结前阶段**：P0–P3 / W4+glue（含 liboqs-512）曾 CPU/`SIM_DIRECT` 全绿；**NPU Encaps/Decaps 卡死风险未排除**  
**上级**：[../INDEX.md](../INDEX.md)  
**参数卡**：[docs/specs/fips203-mlkem512-parameter-card.md](../../../docs/specs/fips203-mlkem512-parameter-card.md)  
**探针树**：[ascendc-tests/history/ml-kem/ml-kem-512/](../../../ascendc-tests/history/ml-kem/ml-kem-512/)（探针树**未**随本包冻结）

| 硬门禁 | 说明 |
|--------|------|
| 活跃写码 | **禁止**以本包为模板或上机入口 |
| 历史查阅 | 可读各 exp `STATUS.md` / customspec；**禁止抄码出门** |

---

## 包内 exp（冻结前绿；仅作历史）

| P | W | 目录 | ID | customspec | CPU | SIM（tick 摘录） |
|---|---|------|----|------------|-----|------------------|
| P3 | W4a | `exp-fips203-mlkem-pke-keygen-k2/` | E13 | [tex](exp-fips203-mlkem-pke-keygen-k2/exp-fips203-mlkem-pke-keygen-k2-实现方案-customspec.tex) | PASS | **230036** |
| P3 | W4a | `exp-fips203-mlkem-pke-encrypt-k2/` | E14 | [tex](exp-fips203-mlkem-pke-encrypt-k2/exp-fips203-mlkem-pke-encrypt-k2-实现方案-customspec.tex) | PASS | **366129**（glue-c 后） |
| P3 | W4a | `exp-fips203-mlkem-pke-decrypt-k2/` | E15 | [tex](exp-fips203-mlkem-pke-decrypt-k2/exp-fips203-mlkem-pke-decrypt-k2-实现方案-customspec.tex) | PASS | **168783** |
| P3 | W4b | `exp-fips203-mlkem-kem-keygen-k2/` | E19 | [tex](exp-fips203-mlkem-kem-keygen-k2/exp-fips203-mlkem-kem-keygen-k2-实现方案-customspec.tex) | PASS | **319957** |
| P3 | W4b | `exp-fips203-mlkem-kem-encaps-k2/` | E20 | [tex](exp-fips203-mlkem-kem-encaps-k2/exp-fips203-mlkem-kem-encaps-k2-实现方案-customspec.tex) | PASS | **427927**（glue-c 后） |
| P3 | W4b | `exp-fips203-mlkem-kem-decaps-k2/` | E21 | [tex](exp-fips203-mlkem-kem-decaps-k2/exp-fips203-mlkem-kem-decaps-k2-实现方案-customspec.tex) | PASS（含 reject） | accept D+E **163062+406837**；reject 亦绿 |
| P3 | W4b | `exp-fips203-mlkem-kem-decaps-ct-k2/` | E21ct | [tex](exp-fips203-mlkem-kem-decaps-ct-k2/exp-fips203-mlkem-kem-decaps-ct-k2-实现方案-customspec.tex) | PASS（含 reject） | accept D+E **163062+405028**；reject 亦绿 |

**端到端 glue（历史脚本）**：[`scripts/exp_kem512_liboqs_roundtrip.sh`](../../../scripts/exp_kem512_liboqs_roundtrip.sh)（默认路径已改指向本 frozen 包；**非**活跃上机入口）
