# AGENT_HANDOFF

**日期**：2026-10-07  
**分支**：`cursor/hidevlab-connect-min-9099`（HiDevLab 连接；PR #24 → main）

---

## ★ HiDevLab（状态摘要 · 非联机入口）

| 项 | 2026-10-07 |
|----|------------|
| 人侧 READY | `hidevlab-npu` = `100.66.15.100`；bin `skip download` |
| Agent | `CONNECT_OK`；`add_custom` NPU `[SUCCESS]`（Ascend910B3） |
| 设备 | `ASCEND_DEVICE_ID=0` |

**联机怎么做**：只看根目录 [`AGENTS.md`](AGENTS.md) 的 **HiDevLab** 那一行（进联机操作说明）。本文不重复步骤。

---

## ★ 真机分流

| 环境 | 文档入口 |
|------|----------|
| **HiDevLab** | **仅** [`AGENTS.md`](AGENTS.md) → HiDevLab |
| **GitCode CANNLab** | [`docs/engineering/CANNLab接入与远程驱动.md`](docs/engineering/CANNLab接入与远程驱动.md) |

**分支**：只认 `cursor/hidevlab-connect-min-9099` → main；**无用户指令禁止再开分支**。

---

## ★ 下一刀（可选）

- 合入 PR #24 到 `main`
- 盒子镜像固化 numpy
- 其它用例按需上板（串行、`ASCEND_DEVICE_ID=0`）
