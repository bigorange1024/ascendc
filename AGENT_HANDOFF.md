# AGENT_HANDOFF

**日期**：2026-10-01  
**分支**：`main` @ `1f824f52`  
**机时**：NPU **offline**（last seen ~09:40Z）；SIM 弃用

## ★ 当前真相

| T | 状态 | 备注 |
|---|------|------|
| liboqs RT 脚本 | **已推送** | `1f824f52` |
| CPU RT 44/65/87 | **全绿** | max=0；accept+reject |
| SIM | **弃用** | Sign 单次 ~30min timeout |
| NPU RT | **阻塞：机 offline** | 控制台启动 → WebIDE bootstrap → 下方一键 |

### 机起来后（唯一入口）
```bash
# CANNLab WebIDE（一次性）
TS_AUTHKEY=… bash /mnt/workspace/ascendc/scripts/cannlab/agent_bootstrap.sh

# Cursor Agent
MLDSA_PARAMS="87 65 44" NPU_TRIALS=1 bash scripts/cannlab/run_mldsa_liboqs_rt_from_agent.sh
```
