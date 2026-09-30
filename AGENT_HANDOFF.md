# AGENT_HANDOFF

**日期**：2026-09-30  
**分支**：`main` tip=`3edc1dad`

---

## ★ 当前（NPU 已跑）

`dsa-mi` 作业：`/mnt/workspace/dsa87_mi_npu_20260930T064002Z` · job `str_dsa_mi_20260930_063931`

| | mi=1 | mi=40 |
|--|------|-------|
| incubating KeyGen | **PASS** ΣTD **2155.8 µs** | **FAIL**（pk 部分实例） |
| incubating Sign | **PASS** **3119.6 µs** | **PASS** |
| incubating Verify | **PASS** **2417.2 µs** | **PASS** |
| stable KeyGen | **PASS** **2151.1 µs** | **FAIL**（同） |
| stable Sign | **PASS** **3120.7 µs** | **PASS** |
| stable Verify | **PASS** **2419.5 µs** | **PASS** |

**结论**：单核 6/6 绿；满核 Sign/Verify 4/4 绿；**仅 KeyGen 多核坏**。

二分：`MULTI_INST∈{2,4,8,16,20,32,40}` KeyGen **全 FAIL**（N=2 即 `inst1` 错）。CPU 孪生 mi=2 曾绿 → **NPU 多 AIV KeyGen 问题**，非满核专属。

## ★ 下一刀

修 KeyGen 多实例（疑 TPipe/UB 或并发路径）；修后再跑 `FULLCHIP_N=40` KeyGen。  
**禁止**挂 keepalive；机可关。
