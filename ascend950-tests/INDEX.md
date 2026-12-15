# ascend950-tests — Ascend **950** / CANN **9.1** 批处理探针（与 910 隔离）

| 规则 | 说明 |
|------|------|
| **定位** | 第三方 Ascend **950PR** 批处理 ML-KEM / ML-DSA 提取与真机冒烟；**不是**本仓 910 交付 |
| **CANN** | **仅**旁路 `~/Ascend91`（9.1.0）；**禁止**用默认 `~/Ascend/cann`→9.0 当验收环境 |
| **真机** | **仅** Ascend **950**（HiDevLab 950PR 等）；**禁止**用 910B `run.sh -r npu/sim` 冒充验收 |
| **与 910 隔离** | **禁止**把本树源码/产物抄进或合并到 `examples/stable|incubating`、`graph-tests/`、`ascendc-tests/`（SHA3/SLH）、`library/` |
| **归档源** | [`../thirdparty/ascend950-pqc-batch/`](../thirdparty/ascend950-pqc-batch/)（gitignore；不进交付） |
| **脚本** | [`../scripts/ascend950/`](../scripts/ascend950/)（`use-cann91` · 本地编译骨架 · HiDevLab sync/smoke） |

**910 主线**仍在：`examples/` · `graph-tests/` · `ascendc-tests/`（SHA3/SLH）· `library/`。本目录是**平行围栏**，不是 incubating 晋级路径。

---

## 本层探针

| 目录 | 简述 |
|------|------|
| [**probe-f203-mlkem-batch-950/**](probe-f203-mlkem-batch-950/) | 批处理 ML-KEM KeyGen/Encaps/Decaps（自包含 `pqc.py`） |
| [**probe-f204-mldsa-batch-950/**](probe-f204-mldsa-batch-950/) | 批处理 ML-DSA KeyGen/Sign/Verify（自包含 `pqc.py`） |
| [**probe-stable-ops-950/**](probe-stable-ops-950/) | **自研 stable** 迁入：ML-KEM Ops12 + ML-DSA aiv/cube/shard + SLH；CANN9.1/950PR 适配；矩阵 **FAIL-FAST** |
| [**PERF-950PR-probe-stable-ops-lean.md**](PERF-950PR-probe-stable-ops-lean.md) | 自研 stable lean 性能全表（ΣTD / T_pipe；列标题中文写清含义） |
| [**STRUCTURE.md**](STRUCTURE.md) | 批处理探针架构说明（编排、runtime、batch/核映射、正确性/性能） |
| [**test_fhe/**](test_fhe/INDEX.md) | **CKKS / 自举子项目**。自举先读 `test_fhe/docs/kb` 与 `test_fhe/docs/graphs`。不晋级 `examples/stable`，不迁入 PQC 的 `rg-*-950` |

**950PR 实机脚本**（正确性 / 性能扫点）：[`../scripts/ascend950/`](../scripts/ascend950/) 的 `run-correctness-950pr.sh` · `run-perf-950pr.sh`。

### 950PR 矩阵快照（2026-11-02 · 勿混入 910 by-route）

| 项 | 结果 |
|----|------|
| 正确性 | **36/36 PASS**（KEM 18 + DSA 18；B=8/56）· stamp `20261102-090013` |
| 性能 **要求** | **全算子**（`run-perf-950pr.sh` 默认/`suite-all`：KEM×3×3 + DSA×3×3 × batch）；窄扫 `suite-smoke`/`suite-mid` 仅冒烟 |
| 性能窄扫（参考） | **24/24 PASS**（仅 Encaps768+Sign65+Verify65）· stamp `20261102-090700` |
| 性能 **suite-all** | **144/144 PASS** · fail=0 · stamp `20261102-101604`（≈18 min） |
| suite-all 峰值摘录 | Encaps768 **1.612e6** @3584 · Sign65 **1.715e5** @1792（B4096 **1.708e5**）· Verify65 **5.832e5** @1792 · KeyGen512 **2.023e6** @3584 |
| 批处理耐久摘要 | [**PERF-950PR-2026-11-02.md**](PERF-950PR-2026-11-02.md)（18 行主表；µs/ops/s；**不是** 910 `ΣTD`/`T_pipe`） |
| 自研 stable lean 性能 | [**PERF-950PR-probe-stable-ops-lean.md**](PERF-950PR-probe-stable-ops-lean.md)（ΣTD / T_pipe；列标题中文写清含义） |
| vs cuPQC@H100 | [**COMPARE-950PR-vs-cuPQC-H100.md**](COMPARE-950PR-vs-cuPQC-H100.md)（Product 已公布的 **6 算子**：KEM-768×3 + DSA-65×3 · suite-all 默认大 batch · ×8 NPU 估 · 分母 Product 官方页；「整卡吃满」已撤回） |
| 探针 STATUS | [KEM](probe-f203-mlkem-batch-950/STATUS.md) · [DSA](probe-f204-mldsa-batch-950/STATUS.md) · [stable-ops](probe-stable-ops-950/STATUS.md) |

> **禁止**把上表数字填进 [`qa/pqc_operators_perf_by_route.md`](../qa/pqc_operators_perf_by_route.md) 的 910B3 路线表。910 表只认 910B3；950 只认本目录 + 上列 PERF 纪要。

---

## 硬禁（Agent / 协作者）

1. **不要混**：本树与 910 路径**不共享** kernel/host 源、不共用 `run.sh -r cpu|sim|npu` 验收口径。  
2. **不要晋级**：禁止把 950 批处理「复制晋级」进 `examples/stable-*`。  
3. **不要默认 CANN**：编译/prepare 前必须 `source ~/Ascend91/cann/set_env.sh` 或 `source scripts/ascend950/use-cann91.sh`。  
4. **不要 910 SIM 当绿**：对本树跑 `Ascend910B4`/`RUN_MODE=sim` 只作缺口探测，**不得**标通过。

骨架命令见各探针 `README.md` 与 [`scripts/ascend950/`](../scripts/ascend950/)。
