# AGENT_HANDOFF

**日期**：2026-10-01  
**分支**：`main`  
**机时**：NPU 不可用；正确性 CPU 已充分

## ★ 当前真相

- **CPU ↔ liboqs**：N=1×3 trial + MI=2 **全绿**（44/65/87）  
- **NPU RT**：唯一硬缺口（安心感）；机修好再跑  
- **门禁**：[`docs/specs/fips204-mldsa-incubating-liboqs-promotion-gate.md`](docs/specs/fips204-mldsa-incubating-liboqs-promotion-gate.md)

### 无 NPU 可做
见门禁文「无 NPU 时仍可做」：registry/STATUS、可选 CPU 加压、晋级脚本骨架。

### 机起来后
```bash
MLDSA_PARAMS="87 65 44" NPU_TRIALS=1 bash scripts/cannlab/run_mldsa_liboqs_rt_from_agent.sh
```
