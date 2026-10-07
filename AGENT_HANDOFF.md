# AGENT_HANDOFF

**日期**：2026-10-07  
**分支**：`cursor/hidevlab-connect-min-9099`（HiDevLab 连接；PR #24 → main）

---

## ★ HiDevLab 连接（已通 + 冒烟绿）

| 侧 | 状态（2026-10-07） |
|----|-------------------|
| 人侧 `webide_start` | **READY**；`hidevlab-npu` = `100.66.15.100`；`skip download`（bin 在 `user_data`） |
| socket | `/tmp/hidevlab-ts/`（勿放 `user_data`） |
| Agent `agent_connect` | **CONNECT_OK** → `7b86f6eeb79b` |
| add_custom NPU | **`[SUCCESS] output matches golden (Ascend910B3)`**（装了 user-site numpy 2.2.6） |
| NPU | 910B3 Health OK；`ASCEND_DEVICE_ID=0` |

**Agent 应对（强制）**：用户贴 READY / `ts_ip` / env 摘要后，**立刻**按  
[`docs/engineering/HiDevLab-Agent连接.md`](docs/engineering/HiDevLab-Agent连接.md) **§0.1** 跑 `agent_connect.sh`，再 `--exec` 用户要的命令。  
短入口：[`scripts/hidevlab/CONNECT.md`](scripts/hidevlab/CONNECT.md)。

**人侧每次开机（轻量）**：

```bash
TS_AUTHKEY='…' bash /workspace/user_data/webide_start.sh
# 须见 step1: binaries present, skip download
# 日志可：HIDEVLAB_TS_LOG=/tmp/hidevlab_ts.log …
```

---

## ★ 真机分流

| 环境 | 主路径 | 文档 |
|------|--------|------|
| **GitCode CANNLab** | Tailscale + `scripts/cannlab/` | [`docs/engineering/CANNLab接入与远程驱动.md`](docs/engineering/CANNLab接入与远程驱动.md) |
| **HiDevLab** | 人 `webide_start` → 贴 READY；Agent `agent_connect` | **[`HiDevLab-Agent连接.md`](docs/engineering/HiDevLab-Agent连接.md)** |

HiDevLab SSH直连约 5 分钟票 → **非** Agent 主通道。  
**分支**：只认 `cursor/hidevlab-connect-min-9099` → main；**无用户指令禁止再开分支**。

---

## ★ 下一刀（可选）

- 合入 PR #24 到 `main`，让所有 Agent 默认有脚本  
- 盒子镜像固化 numpy / 文档注明 get-pip 路径  
- 其它 stable 用例按需上板（串行、`ASCEND_DEVICE_ID=0`）
