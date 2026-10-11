# AGENT_HANDOFF

**日期**：2026-10-11  
**分支**：`cursor/slh-sha2-stable-wave2`（波次 3 扩参同枝）  
**基线**：SLH-DSA **SHAKE+SHA2 × 六参数** × KeyGen/Sign/Verify stable AIV（36 算子）  
**机时**：HiDevLab `hidevlab-npu`

## ★ 本轮：六参数全覆盖（波次 3）

| 项 | 状态 |
|----|------|
| SHAKE 探针扩六参数（可变 n + GM 流式 Sign/Verify） | 已落 |
| stable/incubating 36 树（2×6×3） | 已落 |
| CPU MI∈{1,2} × 36 | **72/72 PASS** |
| NPU MI=1 × 36 | 进行中（`slh_all_npu_mi1_*`） |
| fullchip N∈{1,40} × 全部 | 待采 |
| 正式表 | `qa/pqc_operators_perf.md` §7–§8 待扩六参数行 |

脚本：`HASH=shake|sha2 PARAMS="128s 128f 192s 192f 256s 256f" scripts/hidevlab/slhdsa_aiv_fullchip_taskdur.sh`

## ★ 历史锁定

- meta@32 WriteMetaSlot32；AIV_ONLY；满核=多实例复制  
- SHAKE 默认 OneShot+PermuteFast；SHA2 默认标量 HashF  
- Sign/Verify 大 σ：GM 分段吞吐（禁整颗 σ 上栈）

## 下一任务

1. 收齐 NPU MI=1 → fullchip lean → 写回 pqc §7/§8  
2. 合入 PR
