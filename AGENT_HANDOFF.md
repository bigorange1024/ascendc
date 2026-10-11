# AGENT_HANDOFF

**日期**：2026-10-11  
**分支**：`cursor/slh-sha2-stable-wave2`（波次 2）  
**基线**：SHAKE stable（波次 1）+ SHA2-128f/s stable AIV × KG/Sign/Verify + meta@32  
**机时**：HiDevLab `hidevlab-npu`（Agent **userspace** Tailscale + SOCKS `127.0.0.1:1055`）

## ★ 本轮：FIPS205 SLH-DSA-SHA2 stable 直落（波次 2）

| 项 | 状态 |
|----|------|
| 薄晋级 `exp-*` → `stable-*`（128f/s × KG/Sign/Ver） | 已落树（`sha2/`） |
| MULTI_INST meta@32 + `WriteMetaSlot32` | 同构复用；CPU MI∈{1,2} **12/12**；NPU MI=1 **6/6** |
| fullchip lean ΣTD | stamp `slhdsa_sha2_aiv_fullchip_20261011T070303Z` · **12/12** |
| 正式表 | `qa/pqc_operators_perf.md` §8 |

专文：
- 满核：`qa/2026-10/2026-10-11-SLH-DSA-SHA2-stable满核矩阵.md`
- 脚本：`HASH=sha2 scripts/hidevlab/slhdsa_aiv_fullchip_taskdur.sh`
- 计划：`docs/notes/F205-SLH-DSA-stable直落计划.md`

硬约束：meta 槽 **32B**；禁标量写 `meta[3]`；`KERNEL_TASK_TYPE_AIV_ONLY`；满核=多实例复制；默认标量 HashF。

## ★ 历史锁定（勿回退）

- SHAKE：单核默认 **OneShot+PermuteFast**；batch=N×OneShot（35）；stable stamp `slhdsa_aiv_fullchip_20261011T061544Z`
- SHA2 toy NPU：默认**标量**；MB/PI kill  
- SHA2 Bridge：默认 **N×HashF**（同宽 batch=35）；vs liboqs **36/36**
- SHA2 stable 端到端：本轮盖章

## 下一任务（可选）

1. HashF Bridge 可作附录性能进 stable  
2. 192/256 参数组（若开波次 3）  
3. 授权后合入 `main`
