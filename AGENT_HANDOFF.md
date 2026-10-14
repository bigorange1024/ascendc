# AGENT_HANDOFF

**日期**：2026-10-14  
**分支**：`cursor/slh-sha2-stable-wave2`（local ahead；用户要求暂不 push）  
**基线**：SLH-DSA **SHAKE+SHA2 × 六参数** × KeyGen/Sign/Verify stable AIV（36 算子）+ HashF Bridge 满核  
**机时**：紧张；**有 READY 则连上即跑完整链，不问下一步**

## ★ 机时纪律（钉死）

CONNECT_OK → sync → **整链实验不停** → 写 STATUS → 本地 commit。  
例外才停：卡死 / 安全 / 用户叫停。计划先写进脚本，不边做边问。

一气呵成：`bash scripts/hidevlab/slhdsa_batch_e2e_npu_chain.sh`  
（corr `1:1 1:4 1:8 2:2` + lean 含 `40:1 40:8`）

## ★ P0 — 端到端 `BATCH_INST`（SHAKE-128f Sign）

| 项 | 状态 |
|----|------|
| 语义 | 每核 K 份**完整** Sign；跨签批 hash 服务这 K 份 σ |
| B0 FORS_PRF | 已做；lean 见 STATUS |
| B1 FORS auth | 已做；吞吐无增益 |
| B2 HT/XmssNode | 已做；NPU lean K8 均摊 **−13%** vs K1 |
| **B3 WotsSign+XmssPkFromSig + tile=4** | **代码+CPU PASS**（`49f9705d`）；**NPU lean/满核待机时** |
| SIM | **排除** |
| 当前阻塞 | HiDevLab 配额/联机（DERP `rx=0` 曾现）；等 READY |

### 机时一到立刻执行（勿再问）

1. `agent_connect` → CONNECT_OK  
2. `sync_paths` incubating Sign + `scripts/hidevlab/`  
3. `bash scripts/hidevlab/slhdsa_batch_e2e_npu_chain.sh`  
4. 拉 SUMMARY → 更新 STATUS / qa → 本地 commit（无指令不 push）

## 口径锁定

- 主指标：**Σ Task Duration**；`sig/s=(N×K)/(ΣTD×1e-6)`；**禁 host wall**  
- 表 A：`BATCH_INST=1` · `MULTI_INST∈{1,40}`  
- 表 B：`BATCH_INST=K` 端到端；满核 `N=40×K`  
- meta@32；AIV_ONLY；禁全量 Sign SIM  

## 上轮稳定基线（仍有效）

| 项 | 结果 |
|----|------|
| stable 36 树 CPU/NPU/fullchip | 已绿（见 qa §7–§9） |
| HashF fullchip batch=1/35 | 已绿 |
