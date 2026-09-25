# AGENT_HANDOFF

**日期**：2026-09-25  
**分支**：`cursor/freeze-agent-mldsa-ntt-author-only`

---

## ★ 现行实验

| 项 | 值 |
|----|-----|
| CT | `T-MLDSA-87-KEYGEN` · `permit=DENIED` · retrospective |
| 路线 | **仅 aiv-ntt** |
| 设备 SIM | `probe-f204-aiv-ntt-keygen-device` CPU+SIM PASS · UB/GM 双核 · UB tick **4850517** |
| **T23 满卡模型** | **已锁**：每 AIC/AIV **1 算子实例**（`blockDim=N`）；**禁**单核×20/40 |

---

## ★ 下一刀

| 优先级 | 项 |
|--------|-----|
| P1 | T23：`probe-f203-aiv-multi-inst-kem-keygen` CPU/SIM `MULTI_INST=2` 绿 → 有卡 `N=40` ΣTD |
| P1 | 有卡：`dsa87_keygen_ub_gm_ab.sh`（UB vs GM ΣTD） |
| P2 | cube 同构满卡（`blockDim≤20`） |

---

## ★ 入口

| 项 | 路径 |
|----|------|
| 满卡契约 | `docs/notes/ML-KEM-满卡多实例吞吐模型.md` |
| T23 探针 | `ascendc-tests/probe-f203-aiv-multi-inst-kem-keygen/` |
| 满卡脚本 | `scripts/cannlab/kem1024_fullchip_multi_inst_taskdur.sh` |
| DSA A/B | `scripts/cannlab/dsa87_keygen_ub_gm_ab.sh` |
| DSA KeyGen Device | `ascendc-tests/probe-f204-aiv-ntt-keygen-device/` |
