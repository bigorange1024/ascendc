# probe-f203-mlkem-batch-950 — Ascend **950** 批处理 ML-KEM（自包含）

从 `thirdparty/ascend950-pqc-batch/Ascend-PQC` **提取**的 ML-KEM KeyGen / Encaps / Decaps。  
落在顶层 **`ascend950-tests/`**（**不**在 `ascendc-tests/`、**不**进 `examples/stable|incubating`）。

| 项 | 说明 |
|----|------|
| 上游目标 | Ascend **950** · CANN **9.1.0** · `SOC_VERSION=Ascend950PR_*` · `RUN_MODE=npu` |
| 本机编译 | **仅**旁路 **`~/Ascend91`**（`source ../../scripts/ascend950/use-cann91.sh` 或 `./use-cann91.sh`） |
| 真机测试 | **仅** Ascend **950** 实机（如 HiDevLab 950PR）；**禁止** 910B `run.sh -r npu/sim` 验收 |
| 与 910 隔离 | **禁止**与 `examples/stable|incubating`、`graph-tests/`、`ascendc-tests/`（SHA3/SLH）、`library/` **共享或合并源码** |
| 语义 | 跨请求大 batch 吞吐（默认 B=3584）；勿与本仓 MULTI_INST/分片混读 |
| 来源 | [`thirdparty/ascend950-pqc-batch/`](../../thirdparty/ascend950-pqc-batch/) |

## 布局

```text
ascend950-tests/probe-f203-mlkem-batch-950/
├── pqc.py · _common/ · ML-KEM/ · run.sh · use-cann91.sh
├── STATUS.md · README.md
└── （build/ · runs/ 本地产物，勿当 910 交付）
```

架构（batch / 28-core / runtime）：[`../STRUCTURE.md`](../STRUCTURE.md)。

## 本地编译（Ascend91）

```bash
# 1) 激活 9.1 sidecar（勿动默认 ~/Ascend/cann → 9.0）
source ~/Ascend91/cann/set_env.sh
# 或：source ../../scripts/ascend950/use-cann91.sh

cd ~/ascendc/ascend950-tests/probe-f203-mlkem-batch-950
python3 pqc.py check
bash run.sh prepare-one encaps 768 8
bash run.sh build-950 encaps main    # 设备 .so 重编；SOC 默认 Ascend950PR_9599
```

一键骨架：`bash scripts/ascend950/smoke-local.sh kem`

## 950PR（28 AI cores）正确性 / 性能

```bash
# 真机：source cann 9.1；ASCEND_DEVICE_ID=0；Host 经 glibc235 rebind 后 22.04/2.35 OK
bash run.sh correctness                          # 或 scripts/ascend950/run-correctness-950pr.sh kem
bash run.sh perf encaps 768                      # batch 扫点 → runs/950pr-perf-*/perf-*.{csv,json,md}
# 推荐全算子：bash ../../scripts/ascend950/run-perf-950pr.sh suite-all
# 窄扫冒烟：bash ../../scripts/ascend950/run-perf-950pr.sh suite-smoke
DRY_RUN=1 bash ../../scripts/ascend950/run-perf-950pr.sh suite-all   # 无卡预览命令
```

## 950 真机测试（HiDevLab）

```bash
HIDEVLAB_HOST=hidevlab-950 bash scripts/hidevlab/agent_connect.sh
HIDEVLAB_HOST=hidevlab-950 bash scripts/ascend950/sync-and-smoke-hidevlab.sh
# 解 glibc 后改跑 run-correctness / run-perf，拉回 runs/950pr-*
```

**glibc（2026-11-02）**：预编译 Host 曾需 **GLIBC_2.38**（`__isoc23_strtol`）。已用 `scripts/ascend950/patch-runtime-glibc235.sh` 重绑进 `runtime.tar.gz`（max≤2.34）；`execute.py` 解包后也会自动绑。见 `STATUS.md`。

## 硬禁

1. **不要**用默认 CANN 9.0 跑本探针验收。  
2. **不要**把本目录源码拷进 `examples/stable*` 或与 910 探针混编。  
3. **不要**把 `Ascend910B4`/`RUN_MODE=sim` 试编标为通过（仅缺口探测，已证明失败）。  
4. 本仓无 950 卡时，Host `pqc.py test` 失败属预期，**不是** ABI 回归。

详见 [`STATUS.md`](STATUS.md) · 树索引 [`../INDEX.md`](../INDEX.md)。
