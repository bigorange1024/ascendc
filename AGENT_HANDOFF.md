# AGENT_HANDOFF

**日期**：2026-09-30  
**分支**：`main`

---

## ★ 当前

- stable ML-DSA-87 aiv-ntt ×3 已晋级；云侧 **CPU mi=1/2 绿**；**不补** stable SIM（用户：中午未点名、现无时间）
- **下一刀：NPU** — CANNLab **当前 DISCONNECTED**（ssh_try×2 主机名解析失败）
- 开机后一键（**仅 DSA 单核+满核**，不带 KEM）：
  ```bash
  bash scripts/cannlab/sync_then_run_from_agent.sh dsa-mi
  ```
  配方：`scripts/cannlab/dsa87_stable_incubating_multi_inst_npu.sh`  
  矩阵：incubating+stable × {keygen,sign,verify} × {`MULTI_INST=1`,`40`}；lean ΣTD 默认只采 mi=1

## ★ 用户说「机开了」之后

1. 控制台开机 → WebIDE `agent_bootstrap.sh`  
2. Cursor：`bash scripts/cannlab/sync_then_run_from_agent.sh dsa-mi`  
3. **禁止** git pull / 空等重连 / 测完挂 keepalive

## ★ NPU 口径

| 档 | env |
|----|-----|
| 单核单用例 | `MULTI_INST=1` |
| 满核每核一例 | `MULTI_INST=40`（`FULLCHIP_N` 可改） |
