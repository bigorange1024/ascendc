# AGENT_HANDOFF

**日期**：2026-09-29  
**分支**：`main`（本轮已 push）

---

## ★ 上机测序（你开 NPU 后）

```bash
# Cursor 侧（CANNLab 已 bootstrap）：
bash scripts/cannlab/sync_then_run_from_agent.sh
# 默认 JOB=dsa-then-kem：
#   ① DSA KeyGen+Sign Wire V2 NPU（ACVP + lean ΣTD）
#   ② KEM KeyGen 满核 512+768+1024 × aiv/cube（时间+吞吐）
# 测完禁 keepalive
```

| Phase | 内容 | 脚本 |
|-------|------|------|
| 1 | ML-DSA-87 KeyGen + Sign Wire V2 上板 | `dsa87_wire_v2_npu_retest.sh` |
| 2 | ML-KEM-**512/768/1024** KeyGen 满核 | `kem_fullchip_all_params_taskdur.sh` |

**范围钉死**：满核 = **KEM.KeyGen** multi-inst。Encaps/Decaps 满核探针**未齐**，本批不做。

---

## ★ Wire V2（SIM 已绿 · 待 NPU）

| 项 | SIM | NPU |
|----|-----|-----|
| Sign INTT-exit fuse | tick **6550017** ACVP PASS | **待本批复测** |
| KeyGen | Wire V1 **4406339**；P2R fuse REJECT | **待本批复测** |
| 点积向量 | REJECT | 保持标量 |

---

## ★ 纪律

- CANNLab：**禁 `git pull`**，用 `sync_repo_via_bundle.sh`
- 测完：**禁** `agent_link_keepalive`
- 升 Γ：NPU 绿后再议
