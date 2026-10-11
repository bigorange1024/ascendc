# AGENT_HANDOFF

**日期**：2026-10-11  
**分支**：`cursor/slh-sha2-stable-wave2`  
**基线**：SLH-DSA **SHAKE+SHA2 × 六参数** × KeyGen/Sign/Verify stable AIV（36 算子）+ HashF Bridge 满核  
**机时**：HiDevLab `hidevlab-npu`

## ★ 本轮完成

| 项 | 结果 |
|----|------|
| stable/incubating 36 树 | 已落 |
| CPU MI∈{1,2} × 36 | **72/72 PASS** |
| NPU MI=1 × 36 | **36/36 PASS** |
| E2E fullchip N∈{1,40} | **72/72 PASS**（shake `…T082616Z` · sha2 `…T091211Z`） |
| HashF fullchip batch=1/35 × N∈{1,40} | **48/48 PASS** |
| 正式表 | `qa/pqc_operators_perf.md` **§7** 每核单用例 · **§8** 每核单用例 · **§9** 每核单用例/Batch |

## 口径锁定

- 端到端满核 = **每核单用例**（`MULTI_INST=40`，批开关默认 OFF）  
- HashF 满核 = **每核单用例**（batch=1）或 **每核 Batch**（batch=35）  
- meta@32 WriteMetaSlot32；AIV_ONLY；禁 host wall
