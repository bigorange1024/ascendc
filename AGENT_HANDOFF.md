# AGENT_HANDOFF

**日期**：2026-10-01  
**分支**：`main`  
**机时**：NPU 不可用；**加压不做**

## ★ 当前真相

- CPU ↔ liboqs：N=1×3 + MI=2 **全绿**（44/65/87）  
- registry：44/65 已补；87 已挂 liboqs RT  
- STATUS/INDEX：incubating 已刷新  
- NPU RT：唯一硬缺口  

### 机起来后
```bash
MLDSA_PARAMS="87 65 44" NPU_TRIALS=1 bash scripts/cannlab/run_mldsa_liboqs_rt_from_agent.sh
```
