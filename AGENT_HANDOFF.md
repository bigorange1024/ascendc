# AGENT_HANDOFF

**日期**：2026-09-21  
**分支**：`cursor/hidevlab-connect-min-9099`（HiDevLab 连接；PR #24 → main）

---

## ★ HiDevLab 连接（本会话 P0）

| 侧 | 状态（2026-09-21 探活） |
|----|-------------------------|
| Agent Secrets | `TAILSCALE_AUTHKEY` + `CANNLAB_SSH_KEY` **有**；`materialize` 公钥校验 OK |
| Agent Tailscale | `cursor-agent` 已入网（userspace + SOCKS `1055`） |
| 对端 `hidevlab-npu` | **不在** `tailscale status` → 人侧 WebIDE **尚未**跑通 `webide_start.sh` / 节点离线 |
| `bash scripts/hidevlab/agent_connect.sh` | exit 5：`!! 连不上 hidevlab-npu:2222`（重试 5 次） |

**人侧下一刀（WebIDE，无 git）**：

```bash
# 须用含 /tmp socket 的新脚本（见 connect-min）；旧脚本 socket 放 user_data 会假死
TS_AUTHKEY='…' bash /workspace/user_data/webide_start.sh
# 成功：===== READY ===== 且 ts_ip=100.…
# 把 /workspace/user_data/hidevlab_tailscale.env 摘要贴回 Agent（勿贴 key）
```

假死排查：[`docs/engineering/HiDevLab-Agent连接.md`](docs/engineering/HiDevLab-Agent连接.md) §4（socket 必须 `/tmp/hidevlab-ts/`；下载 90s 超时）。

---

## ★ 真机分流

| 环境 | 主路径 | 文档 |
|------|--------|------|
| **GitCode CANNLab** | Tailscale + `scripts/cannlab/`（Agent 远程驱动） | [`docs/engineering/CANNLab接入与远程驱动.md`](docs/engineering/CANNLab接入与远程驱动.md) |
| **HiDevLab** | 人：`webide_start.sh`；Agent：`agent_connect.sh`（WebIDE 常无 git） | **[`docs/engineering/HiDevLab-Agent连接.md`](docs/engineering/HiDevLab-Agent连接.md)** · [`HiDevLab-WebIDE操作手册.md`](docs/engineering/HiDevLab-WebIDE操作手册.md) |

HiDevLab SSH直连约 5 分钟票 → **非** Agent 主通道。  
**分支收口（HiDevLab）**：`ffc6` 已并入 `cursor/hidevlab-connect-min-9099`（`/tmp` socket + 下载超时）；勿再开第二根。合入后只认 **9099 → main**。

---

## ★ 定位

**stable Ops12 1024/768/512**：SIM + NPU 正确性/RT 已绿（hang=0）；中文注释已在 `main`。  
指标：[`qa/active_metrics_summary.md`](qa/active_metrics_summary.md)。吞吐加压仍见 **T-npu-throughput**。

**分支收口**：`cursor/kem-2launch-sticky-1534` 任务完成 — PR [#18](https://github.com/bigorange1024/ascendc/pull/18) 已合入；远程/本地分支已删（2026-09-21）。后续只在 **`main`** 工作。

---

## ★ 已完成

| 项 | 证据 |
|----|------|
| 1024/768/512 Ops12 NPU + RT | `qa/artifacts/stable-ops12-*` · 纪要 09-17/09-18 |
| 512/768 AscendC 中文注释 | `0b204468` / `d24a256` on `main` |
| sticky 收口 | PR #18 MERGED；`origin/cursor/kem-2launch-sticky-1534` 已删 |

---

## ★ 下一刀

| 优先级 | 项 |
|--------|-----|
| P0 | **SHA3 R4 已回灌 shared**（CPU 绿）；待用户授权 **NPU** 正确性 + ΣTD + **T-npu-throughput**（跳过 SIM） |
| P1 | 回灌证据：`tmp/sha3-opt-extract/REVIEW_GM_SYNC.md` · `/opt/cursor/artifacts/sha3-opt-cpu-tests.log` |

---

## ★ 入口

| 项 | 路径 |
|----|------|
| 1024 Ops12 stable | `examples/stable/ml-kem/ml-kem-1024/{cube-ntt,aiv-ntt}/` |
| 512/768 Ops12 stable | `examples/stable/ml-kem/ml-kem-{512,768}/{cube-ntt,aiv-ntt}/` |
| 512/768 冻结旧树（只读） | `examples/frozen/frozen-exp-mlkem-{512,768}-incubating/` |
| SHA3 优化包（本地） | `thirdparty/sha3-ascendc-opt/` · 提取/分析 `tmp/sha3-opt-extract/` |
| 指标 | `qa/active_metrics_summary.md` |
| CANNLab / HiDevLab | `scripts/cannlab/` · `scripts/hidevlab/` |
| TODO | `qa/TODO.md` |
