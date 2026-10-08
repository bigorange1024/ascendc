# AGENT_HANDOFF

**日期**：2026-10-08  
**分支**：`main`  
**基线**：**`v1.0`**（见 [`docs/notes/v1.0-baseline.md`](docs/notes/v1.0-baseline.md)）  
**机时**：HiDevLab **已关机**

## ★ 当前真相

- KEM + ML-DSA **stable 交付齐**；性能表 [`qa/pqc_operators_perf.md`](qa/pqc_operators_perf.md)
- **SLH 标量 device**：NPU 正确性+ΣTD 6/6；探针 `probe-f205-slhdsa-shake-device`；Host smoke → `history/`
- **现行 CT**：[`T-SLHDSA-SHAKE-VEC`](docs/specs/closure-tables/T-SLHDSA-SHAKE-VEC.yaml)（批哈希 · SIM 优先）· `next=Probe` · 队首 **`C-SLHDSA-SHAKE-BATCH-BRIDGE`**
- RG：[`docs/rg-slhdsa-shake-vec.yaml`](docs/rg-slhdsa-shake-vec.yaml) · 缺项 [`docs/notes/F205-SLH-DSA-SHAKE-向量化缺项与方法.md`](docs/notes/F205-SLH-DSA-SHAKE-向量化缺项与方法.md)
- **TODO 打开项**：T-pipeline · T-colleague-brief（另册）

## 下一任务

**Probe E1**：建 `probe-f205-slhdsa-shake-hash-batch`（或等价），SIM 上证拼包→`C-SHAKE-XOF` batch→拆包与标量一致。未 push。
