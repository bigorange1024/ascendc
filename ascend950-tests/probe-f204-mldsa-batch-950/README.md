# probe-f204-mldsa-batch-950 — Ascend **950** 批处理 ML-DSA（自包含）

从 `thirdparty/ascend950-pqc-batch/Ascend-PQC` **提取**的 ML-DSA KeyGen / Sign / Verify。  
落在顶层 **`ascend950-tests/`**（**不**在 `ascendc-tests/`、**不**进 `examples/stable|incubating`）。

| 项 | 说明 |
|----|------|
| 上游目标 | Ascend **950** · CANN **9.1.0** · `SOC_VERSION=Ascend950PR_*` · `RUN_MODE=npu` |
| 本机编译 | **仅**旁路 **`~/Ascend91`**（`source ../../scripts/ascend950/use-cann91.sh` 或 `./use-cann91.sh`） |
| 真机测试 | **仅** Ascend **950** 实机；**禁止** 910B `run.sh -r npu/sim` 验收 |
| 与 910 隔离 | **禁止**与 `examples/stable|incubating`、`graph-tests/`、`ascendc-tests/`、`library/` **共享或合并源码** |
| 语义 | 跨请求大 batch 吞吐（Sign/Verify 默认 B=4096）；勿与本仓 MULTI_INST/分片混读 |
| 来源 | [`thirdparty/ascend950-pqc-batch/`](../../thirdparty/ascend950-pqc-batch/) |

## 布局

```text
ascend950-tests/probe-f204-mldsa-batch-950/
├── pqc.py · _common/ · ML-DSA/ · run.sh · use-cann91.sh
├── STATUS.md · README.md
└── （build/ · runs/ 本地产物）
```

架构：[`../STRUCTURE.md`](../STRUCTURE.md)。

## 本地编译（Ascend91）

```bash
source ~/Ascend91/cann/set_env.sh
# 或：source ../../scripts/ascend950/use-cann91.sh

cd ~/ascendc/ascend950-tests/probe-f204-mldsa-batch-950
python3 pqc.py check
bash run.sh prepare-one sign 65 8
bash run.sh build-950 sign main
```

一键骨架：`bash scripts/ascend950/smoke-local.sh dsa`

## 950PR（28 AI cores）正确性 / 性能

```bash
bash run.sh correctness
bash run.sh perf sign 65
# 推荐全算子：bash ../../scripts/ascend950/run-perf-950pr.sh suite-all
# 窄扫冒烟：bash ../../scripts/ascend950/run-perf-950pr.sh suite-smoke
```

## 950 真机测试（HiDevLab）

```bash
HIDEVLAB_HOST=hidevlab-950 bash scripts/hidevlab/agent_connect.sh
HIDEVLAB_HOST=hidevlab-950 bash scripts/ascend950/sync-and-smoke-hidevlab.sh
```

**glibc**：同 KEM — Host 已重绑至 ≤2.34（`scripts/ascend950/patch-runtime-glibc235.sh`）。见 `STATUS.md`。

## 硬禁

与 KEM 探针相同：Ascend91 本地编、950 真机测；**禁止**混入 910 交付树；**禁止** 910 SIM 当绿。

详见 [`STATUS.md`](STATUS.md) · 树索引 [`../INDEX.md`](../INDEX.md) · 姊妹 [`../probe-f203-mlkem-batch-950/`](../probe-f203-mlkem-batch-950/)。
