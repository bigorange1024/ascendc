# AGENT_HANDOFF

**日期**：2026-10-01  
**分支**：`main`  
**机时**：NPU 上跑 liboqs RT（**禁 SIM**——Sign SIM 单次 30min 超时）

## ★ 当前真相

| T | 状态 | 备注 |
|---|------|------|
| incubating 44/65/87 吞吐 | **已落盘** | `MULTI_INST`×`RUN_ITERS` |
| liboqs RT 脚本 | **已落盘** | `scripts/incubating_mldsa_liboqs_roundtrip.sh` |
| CPU RT 44/65/87 | **全绿** | KG→Sign→VFY accept+reject |
| SIM RT | **弃用本轮** | Sign-44 SIM wall≈1800s timeout；改 NPU |
| NPU RT | **进行中** | `bash scripts/cannlab/run_mldsa_liboqs_rt_from_agent.sh` |

### 入口
```bash
# 本机（已绿）
MLDSA_PARAMS="87 65 44" CPU_TRIALS=1 SIM_TRIALS=0 bash scripts/incubating_mldsa_liboqs_roundtrip.sh

# NPU（推荐）
MLDSA_PARAMS="87 65 44" NPU_TRIALS=1 bash scripts/cannlab/run_mldsa_liboqs_rt_from_agent.sh
```

### 纪律
- main only；SIM 太慢勿作晋级默认路径
