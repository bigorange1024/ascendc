# AGENT_HANDOFF

**日期**：2026-10-26  
**分支**：`cursor/fips205-internal-host-io`  
**机时**：**要用**（HiDevLab `hidevlab-npu` / `100.66.15.100` 上机中）

## ★ 现行真相

- **对外性能主口径 = Host `T_io`**；ΣTD 旁注。
- HiDevLab CONNECT_OK；tip 脚本已抽出同步；`liboqs_kem_ref` aarch64 已编好。
- **修**：满核迁入 stable 的 18 份 `gen_data.py` `REPO` 深度 `parents[1]→parents[5]`（tip `c1a064d4`）。
- **进行中**：SLH 表 A（shake→sha2）`pending_tio_20261026T083702Z`；冒烟 SLH T_io OK。
- 排队：KEM §4 满核 → SLH 表 B → 刷 `qa/pqc_operators_perf.md`。

## ★ 下一刀

1. 等 SLH A 完 → 立刻跑 `kem_fullchip_all_params_taskdur.sh`
2. 再跑表 B 链
3. 写回 §4 / §7–§8 主栏（ΣTD 留脚注）后才可「不用了」
