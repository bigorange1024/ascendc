# AGENT_HANDOFF

**日期**：2026-10-16  
**分支**：`cursor/slh-sha2-stable-wave2`（已 push · PR #31）  
**机时**：**CANNLab 已关机**（用户 2026-10-16 收束）；下次上机重新 bootstrap，`which_npu.sh` 选机，勿写死主机名。

## ★ 当日完成 — ML-DSA 每核 `RUN_ITERS`

| 项 | 状态 |
|----|------|
| 范围 | stable AIV · ps∈{44,65,87} × {keygen,sign,verify} × N∈{8,40} × R∈{2,8,32} |
| 结果 | **54/54 PASS**（各 18） |
| 87 契约 | 新移植 `MULTI_INST×RUN_ITERS`（Host+entry+gen_data）；CPU+NPU 均 PASS |
| 读数 | KG/Ver：R=8 平台（相对表6 R=1 约 +2–6%）；Sign：多 rnd 平均 κ，吞吐勿与表6 单向量横比 |
| 日志 | [`qa/2026-10/2026-10-16-ML-DSA-44-Verify-每核RUN_ITERS计划.md`](qa/2026-10/2026-10-16-ML-DSA-44-Verify-每核RUN_ITERS计划.md) |
| 脚本 | `scripts/hidevlab/mldsa_ops_run_iters_lean.sh` |

## ★ 机时纪律（钉死）

CONNECT_OK → sync → **整链不停** → STATUS → 本地 commit。例外才停。  
测完 **禁止** keepalive。关机后禁止空转 `agent_connect`。

## ★ 仍有效基线 — SLH `BATCH_INST`（2026-10-15）

**范围**：HASH∈{shake,sha2} × 六参数 × KG/Sign/Ver = **36**；NPU 加固复测 **108/108 PASS**  
`slhdsa_batch_allparams_retest_20261015T005622Z`。主表 §7/§8 表 B；HashF Bridge 已迁出主表至 `qa/2026-10/2026-10-11-SLH-DSA-HashF-Bridge满核矩阵.md`。

链：
- 全参数 BATCH：`scripts/hidevlab/slhdsa_batch_allparams_e2e_npu_chain.sh`
- Sign only：`scripts/hidevlab/slhdsa_batch_e2e_npu_chain.sh`
- KeyGen+Verify 128f：`scripts/hidevlab/slhdsa_batch_kv_e2e_npu_chain.sh`

### 口径

- SHAKE-128*（n=16）：跨槽 Hash 批  
- SHAKE-192/256 与 SHA2：核内串行槽  
- ΣTD µs；`ops/s=(N×K)/(ΣTD×1e-6)`；禁 host wall  
