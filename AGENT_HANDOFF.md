# AGENT_HANDOFF

**日期**：2026-09-21  
**分支**：`main`（现行工作分支）

---

## ★ 真机分流

| 环境 | 主路径 | 文档 |
|------|--------|------|
| **GitCode CANNLab** | Tailscale + `scripts/cannlab/`；同步用 `sync_repo_via_bundle.sh`；host-arch 门禁 `ensure_host_arch_liboqs_refs.sh`；**禁止** `agent_link_keepalive` 空转 | [`docs/engineering/CANNLab接入与远程驱动.md`](docs/engineering/CANNLab接入与远程驱动.md) §4 / §4.1 / §5 |
| **HiDevLab** | **WebIDE + Git 配方**（Agent 不长 SSH） | [`docs/engineering/HiDevLab-WebIDE操作手册.md`](docs/engineering/HiDevLab-WebIDE操作手册.md) |

HiDevLab SSH直连约 5 分钟票 → **非** Agent 主通道。  
开机口令：`bash /workspace/ascendc/scripts/hidevlab/webide_boot.sh`（再粘贴配方）。

---

## ★ 定位

**stable Ops12 1024/768/512**：SIM + NPU 正确性/RT 已绿（hang=0）。  
**SHA3 R4**（`798617e0` + 本轮 tooling）：全量 NPU 重测 **正确性 36/36 · KEM RT 6/6 · hang=0**（跳过 SIM）。

指标：[`qa/active_metrics_summary.md`](qa/active_metrics_summary.md)。  
证据：[`/opt/cursor/artifacts/sha3-r4-full-retest/FINAL_SUMMARY.md`](/opt/cursor/artifacts/sha3-r4-full-retest/FINAL_SUMMARY.md) · 纪要 [`qa/2026-09/2026-09-21-SHA3-R4-全量Ops12-NPU重测.md`](qa/2026-09/2026-09-21-SHA3-R4-全量Ops12-NPU重测.md)。

**分支收口**：`cursor/kem-2launch-sticky-1534` 任务完成 — PR [#18](https://github.com/bigorange1024/ascendc/pull/18) 已合入；远程/本地分支已删。后续只在 **`main`** 工作。

---

## ★ 已完成

| 项 | 证据 |
|----|------|
| 1024/768/512 Ops12 NPU + RT（旧基线） | `qa/artifacts/stable-ops12-*` · 纪要 09-17/09-18 |
| SHA3 R4 回灌 shared | `798617e0` |
| SHA3 R4 全量 NPU 重测 | 36/36 + RT 6/6 · hang=0 · 纪要 09-21 |
| host-arch liboqs ref 门禁 | `ensure_host_arch_liboqs_refs.sh` · CANNLab §4.1 |

---

## ★ 下一刀

| 优先级 | 项 |
|--------|-----|
| P2 | `pass-shake128` `batch_mixed` NPU（`aclError:507015`）OPT 前既有；与 R4 无关 |
| P1 | T-npu-throughput 全 Ops12 多流 / 系统级 QPS（hash-heavy / 本轮 lean 已有 Σus→ops/s） |

---

## ★ 入口

| 项 | 路径 |
|----|------|
| 1024 Ops12 stable | `examples/stable/ml-kem/ml-kem-1024/{cube-ntt,aiv-ntt}/` |
| 512/768 Ops12 stable | `examples/stable/ml-kem/ml-kem-{512,768}/{cube-ntt,aiv-ntt}/` |
| CANNLab sync | `scripts/cannlab/sync_repo_via_bundle.sh` |
| host-arch refs | `scripts/ensure_host_arch_liboqs_refs.sh` |
| 指标 | `qa/active_metrics_summary.md` |
| TODO | `qa/TODO.md` |
