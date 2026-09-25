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

## ★ 下一刀（实机顺序 · 用户钉死）

| 步 | 项 | 命令 |
|----|-----|------|
| 0 | 开机 sync→交测 | `bash scripts/cannlab/sync_then_run_from_agent.sh`（默认整链） |
| **①** | **ML-DSA KeyGen** 正确性 + 性能（UB/GM ΣTD） | 同上 Phase1 / 或 `… dsa-ab` |
| **②** | **ML-KEM 满核** 时间与吞吐（aiv≤40 / cube≤20） | 同上 Phase2 / 或 `… fullchip` |
| 收工 | **禁止**挂 `agent_link_keepalive` | 任务内心跳结束即杀；空闲交给 watchdog/控制台 |

**禁**：`git pull` · 纠结连接空等 · 测完空转心跳占卡。

---

## ★ 入口

| 项 | 路径 |
|----|------|
| **开机一键** | `scripts/cannlab/sync_then_run_from_agent.sh`（默认 `dsa-then-kem`） |
| DSA A/B | `scripts/cannlab/dsa87_keygen_ub_gm_ab.sh` |
| KEM 满核 | `scripts/cannlab/kem1024_fullchip_multi_inst_taskdur.sh` |
| 契约 | `docs/notes/ML-KEM-满卡多实例吞吐模型.md` |
| CANNLab 铁律 | `docs/engineering/CANNLab接入与远程驱动.md` 文首 |
