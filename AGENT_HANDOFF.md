# AGENT_HANDOFF

**日期**：2026-09-25  
**分支**：`cursor/freeze-agent-mldsa-ntt-author-only`

---

## ★ 现行

| 项 | 值 |
|----|-----|
| T23 满卡 | **aiv + cube 双探针齐**；每槽 1 完整算子实例 |
| aiv | `probe-f203-aiv-multi-inst-kem-keygen` CPU+SIM N=2 PASS |
| cube | `probe-f203-cube-multi-inst-kem-keygen` SIM N=1/2 PASS（tick≈1.20M） |
| 坑 | MIX 下 AIV 的 `GetBlockIdx()` 是全局 AIV 号 → 须 `/2` 得 AIC；否则 SyncAll 死锁 |

---

## ★ 下一刀

| 优先级 | 项 |
|--------|-----|
| P1 | 有卡：`MULTI_INST=20` cube + `=40` aiv ΣTD（`kem1024_fullchip_multi_inst_taskdur.sh`） |
| P1 | DSA UB/GM A/B（`dsa87_keygen_ub_gm_ab.sh`） |

---

## ★ 入口

| 项 | 路径 |
|----|------|
| 契约 | `docs/notes/ML-KEM-满卡多实例吞吐模型.md` |
| cube 探针 | `ascendc-tests/probe-f203-cube-multi-inst-kem-keygen/` |
| aiv 探针 | `ascendc-tests/probe-f203-aiv-multi-inst-kem-keygen/` |
| 满卡脚本 | `scripts/cannlab/kem1024_fullchip_multi_inst_taskdur.sh` |
