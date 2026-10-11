# AGENT_HANDOFF

**日期**：2026-10-11  
**分支**：见当前 git（wave-1 SLH stable 待 PR）  
**基线**：SHAKE stable AIV 128f/s × KG/Sign/Verify + meta@32；SHA2 公共库/探针仍在工作树  
**机时**：HiDevLab `hidevlab-npu`（Agent **userspace** Tailscale + SOCKS `127.0.0.1:1055`）

## ★ 本轮：FIPS205 SLH-DSA-SHAKE stable 直落（波次 1）

| 项 | 状态 |
|----|------|
| 薄晋级 `exp-*` → `stable-*`（128f/s × KG/Sign/Ver） | 已落树 |
| MULTI_INST meta@32 + `WriteMetaSlot32` | **已修**；NPU 128s verify N=40 **40/40** |
| fullchip lean ΣTD | stamp `slhdsa_aiv_fullchip_20261011T061544Z` · **12/12** |
| 正式表 | `qa/pqc_operators_perf.md` §7 |

专文：
- 满核：`qa/2026-10/2026-10-11-SLH-DSA-SHAKE-stable满核矩阵.md`
- meta32：`qa/2026-10/2026-10-11-SLH-DSA-SHAKE-MULTI_INST-meta32.md`
- 计划：`docs/notes/F205-SLH-DSA-stable直落计划.md`

脚本：`scripts/hidevlab/slhdsa_aiv_fullchip_taskdur.sh`

硬约束：meta 槽 **32B**；禁标量写 `meta[3]`；`KERNEL_TASK_TYPE_AIV_ONLY`；满核=多实例复制。

## ★ 历史锁定（勿回退）

- SHAKE：单核默认 **OneShot+PermuteFast**；batch=N×OneShot（35）  
- SHA2 toy NPU：默认**标量**；MB/PI kill  
- SHA2 Bridge：默认 **N×HashF**（同宽 batch=35）；vs liboqs **36/36**

## 下一任务（可选）

1. 波次 2：SHA2-128f/s 端到端 stable（先补 device NPU 单核）  
2. HashF Bridge 可作附录性能进 stable  
3. 授权后继续 commit/push 未纳入本 PR 的 SHA2 探针大块（若拆 PR）
