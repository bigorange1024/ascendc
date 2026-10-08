# AGENT_HANDOFF

**日期**：2026-10-08  
**分支**：`main`  
**基线**：**`v1.0`**（见 [`docs/notes/v1.0-baseline.md`](docs/notes/v1.0-baseline.md)）  
**机时**：HiDevLab **已关机**

## ★ 当前真相

- KEM + ML-DSA **stable 交付齐**；性能表 [`qa/pqc_operators_perf.md`](qa/pqc_operators_perf.md)
- **SLH 标量 device**：NPU 正确性+ΣTD 6/6；探针 `probe-f205-slhdsa-shake-device`
- **E1 Bridge**：batch 扫线至 64 · 摊销至 ~1.77× vs 多次 b=1
- **E2/E3 WOTS leaf0 批**：CPU+SIM PASS · tick **3322365** vs 标量 **3365080**（**+1.3%**）
- **现行 CT**：[`T-SLHDSA-SHAKE-VEC`](docs/specs/closure-tables/T-SLHDSA-SHAKE-VEC.yaml) · `next=Probe` · `missing_probe` 队首 **`C-SLHDSA-FORS-BATCH-SIM`**
- 过夜工程纪要：[`qa/2026-10/2026-10-08-SLH-DSA-E2-WOTS批与E1扫线.md`](qa/2026-10/2026-10-08-SLH-DSA-E2-WOTS批与E1扫线.md)

## 下一任务

**Probe E4**：FORS 同层批 SHAKE（`C-SLHDSA-FORS-BATCH-SIM`，128f k=33 优先）。未 push。
