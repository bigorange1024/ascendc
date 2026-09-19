# AGENT_HANDOFF

**日期**：2026-09-19  
**分支**：`cursor/kem-2launch-sticky-1534`（拟成为 `main` 工程主体；`examples/` / `ascendc-tests/` 以本分支为准）

---

## ★ 真机分流

| 环境 | 主路径 | 文档 |
|------|--------|------|
| **GitCode CANNLab** | Tailscale + `scripts/cannlab/`（Agent 远程驱动） | [`docs/engineering/CANNLab接入与远程驱动.md`](docs/engineering/CANNLab接入与远程驱动.md) |
| **HiDevLab** | **WebIDE + Git 配方**（Agent 不长 SSH） | [`docs/engineering/HiDevLab-WebIDE操作手册.md`](docs/engineering/HiDevLab-WebIDE操作手册.md) |

HiDevLab SSH直连约 5 分钟票 → **非** Agent 主通道。  
开机口令：`bash /workspace/ascendc/scripts/hidevlab/webide_boot.sh`（再粘贴配方）。

---

## ★ 定位

**stable Ops12 1024**：SIM + NPU 正确性/RT 已绿。  
**stable Ops12 512/768**：`#交付#` 24× `stable-*`；SIM Part A **24/24** + Part B RT **4/4**；NPU 正确性 **24/24** + KEM RT **4/4**（hang=0）。  
指标：[`qa/active_metrics_summary.md`](qa/active_metrics_summary.md)。吞吐加压仍见 **T-npu-throughput**。

---

## ★ 已完成

| 项 | 证据 |
|----|------|
| 1024 stable NPU×10 + KEM RT | `qa/artifacts/stable-ops12-npu10-20260917/` · `…-kem-rt-20260917T082030Z/` |
| 512/768 stable SIM Part A/B | `qa/artifacts/stable-ops12-512-768-sim/` |
| 512/768 stable NPU×5 + KEM RT | `qa/artifacts/stable-ops12-512-768-npu-20260918T162036Z/` · `…-kem-rt-npu-20260918T165136Z/` |
| merge `origin/main` HiDevLab | WebIDE boot/手册合入本分支（2026-09-19） |
| 512/768 AscendC 中文注释补强 | `scripts/enrich_stable_ops12_cn_comments.py` + aiv 分段；已推 `main` |

---

## ★ 下一刀

| 优先级 | 项 |
|--------|-----|
| P0 | 本分支经 PR **合入 / 取代 `main`**（用户已定：算子与 `examples`/`ascendc-tests` 以本分支为准） |
| P1 | **T-npu-throughput**：持续加压 / 多流 QPS（勿把 host_wall 当吞吐） |

---

## ★ 入口

| 项 | 路径 |
|----|------|
| 1024 Ops12 stable | `examples/stable/ml-kem/ml-kem-1024/{cube-ntt,aiv-ntt}/` |
| 512/768 Ops12 stable | `examples/stable/ml-kem/ml-kem-{512,768}/{cube-ntt,aiv-ntt}/` |
| 512/768 冻结旧树（只读） | `examples/frozen/frozen-exp-mlkem-{512,768}-incubating/` |
| 指标 | `qa/active_metrics_summary.md` |
| CANNLab 驱动 | `scripts/cannlab/` |
| HiDevLab 驱动 | `scripts/hidevlab/` |
| TODO | `qa/TODO.md`（T512/T768 已关；T-npu-throughput 开） |
