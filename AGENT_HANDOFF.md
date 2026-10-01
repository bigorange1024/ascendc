# AGENT_HANDOFF

**日期**：2026-10-01  
**分支**：`main`  
**机时**：NPU 仍挂；CPU 扩测继续

## ★ 当前真相

| T | 状态 | 备注 |
|---|------|------|
| CPU RT N=1 ×3 trial | **全绿** | 87/65/44；log `mldsa_liboqs_rt_cpu_t3*` |
| CPU RT MULTI_INST=2 | **全绿** | 87/65/44 ×1 trial |
| NPU RT | **阻塞** | 服务器启动问题，勿轮询 |
| SIM | **弃用** | Sign ~30min timeout |

### CPU 入口
```bash
MLDSA_PARAMS="87 65 44" CPU_TRIALS=3 SIM_TRIALS=0 bash scripts/incubating_mldsa_liboqs_roundtrip.sh
MULTI_INST=2 MLDSA_PARAMS="87 65 44" CPU_TRIALS=1 SIM_TRIALS=0 bash scripts/incubating_mldsa_liboqs_roundtrip.sh
```
