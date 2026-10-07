# HiDevLab Agent 连接（入口）

**完整说明（请 Agent 打开）**：[`docs/engineering/HiDevLab-Agent连接.md`](../../docs/engineering/HiDevLab-Agent连接.md)

## 一句话

- **人 / WebIDE**：`TS_AUTHKEY='…' bash /workspace/user_data/webide_start.sh` → 把 `READY` / `ts_ip` 贴回聊天  
- **Cursor Agent（见到 READY 后）**：`bash scripts/hidevlab/agent_connect.sh` → 再 `--exec` 跑远端命令  

详见该文档 **§0.1「用户反馈 READY 时 Agent 必做」**。
