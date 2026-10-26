# AGENT_HANDOFF

**日期**：2026-10-26  
**分支**：`cursor/fips205-internal-host-io`  
**机时**：**要用**（卡当前离线；待上机重测 §4 + SLH 表 A/B）

## ★ 现行真相

- **对外性能主口径 = Host `T_io`**；ΣTD 仅旁注/分解。
- 已刷 T_io：KEM/DSA §3/§5/§6；F205 表 C.0。
- **待上机重测（脚本已改）**：KEM §4 满核；SLH §7/§8 表 A（N×K=1）+ 表 B（N×K）。
- 一键：`bash scripts/cannlab/remasure_pending_tio.sh`
- 清单：`qa/2026-10/2026-10-26-待T_io重测清单.md`
- F205 只认两模型：① 多核单用例（C.0）② N 核每核 K 用例（A=K=1，B=变 K）

## ★ 下一刀

1. CANNLab 在线后 sync → `remasure_pending_tio.sh`
2. 用产物刷 `qa/pqc_operators_perf.md` §4 / §7–§8 表 A/B 主栏；旧 ΣTD 留脚注
3. 刷完且写回后才可答「不用了」
