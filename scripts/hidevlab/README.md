# scripts/hidevlab — HiDevLab（昇腾在线开发）辅助

与 GitCode CANNLab（`scripts/cannlab/`）**分开维护**。仓库级入口地图：[`../README.md`](../README.md)。

**联机入口**：根目录 [`AGENTS.md`](../../AGENTS.md) → **HiDevLab**（正文 [`docs/engineering/HiDevLab联机操作说明.md`](../../docs/engineering/HiDevLab联机操作说明.md)）。本 README 不是联机入口。

| 文件 | 作用 |
|------|------|
| [`webide_start.sh`](webide_start.sh) | **人侧每次开机**：持久化脚本 + 调 `hidevlab_ts`（+ 可选 `webide_boot`） |
| [`hidevlab_ts.sh`](hidevlab_ts.sh) | Tailscale / sshd / serve |
| [`webide_boot.sh`](webide_boot.sh) | 配 CANN/`LD_LIBRARY_PATH`/设备号、写 `/workspace/hidevlab_env.sh` |
| [`agent_connect.sh`](agent_connect.sh) | **Agent 侧**探活 / `--exec` / `--export`（SOCKS；不可用时回退 `tailscale nc`） |
| [`materialize_ssh_key.sh`](materialize_ssh_key.sh) | `CANNLAB_SSH_KEY` 私钥格式兜底（由 `agent_connect` 调用） |
| [`lib_ssh.sh`](lib_ssh.sh) | 同步用 SSH 数组与 rsync 排除项 |
| [`sync_paths.sh`](sync_paths.sh) | **推荐**：增量同步指定子树（`--smoke-add-custom`） |
| [`sync_repo_via_bundle.sh`](sync_repo_via_bundle.sh) | git bundle → 远端 `/workspace/ascendc`（整 tip；体积大时慎用） |
| [`webide_recipe.sh`](webide_recipe.sh) | 打印可贴进 WebIDE 的真机配方（不 SSH） |
| [`mldsa_npu_hang_stress.sh`](mldsa_npu_hang_stress.sh) | stable ML-DSA **同卡连跑×N**（默认 cube×30）查粘性卡死 |
| [`mldsa_aiv_fullchip_taskdur.sh`](mldsa_aiv_fullchip_taskdur.sh) · [`mldsa_stable_cube_fullchip_taskdur.sh`](mldsa_stable_cube_fullchip_taskdur.sh) | AIV/Cube 满核 lean ΣTD |
| [`mldsa_shard_single_inst_npu.sh`](mldsa_shard_single_inst_npu.sh) | F204 多核**单用例**分片 · 主口径 T_io（对照 base N=1） |
| [`slhdsa_aiv_fullchip_taskdur.sh`](slhdsa_aiv_fullchip_taskdur.sh) | SLH-DSA stable AIV 单核+满核 lean ΣTD（`HASH=shake|sha2`） |
| [`slhdsa_npu_lean_taskdur.sh`](slhdsa_npu_lean_taskdur.sh) | SLH-DSA 实验探针 NPU lean ΣTD（128s/f × KG/Sign/Ver） |
| [`sign_wots_pk_batch_npu_lean.sh`](sign_wots_pk_batch_npu_lean.sh) | incubating Sign-128f · `SLH_WOTS_PK_BATCH` A/B NPU lean ΣTD（须 `SLH_MODE=sign`） |
| [`sign_192f_wots_pk_batch_npu_lean.sh`](sign_192f_wots_pk_batch_npu_lean.sh) | incubating Sign-192f · kN=24/kLen=51 WOTS_PK A/B NPU lean ΣTD |
| [`sign_256f_wots_pk_batch_npu_lean.sh`](sign_256f_wots_pk_batch_npu_lean.sh) | incubating Sign-256f · kN=32/kLen=67 WOTS_PK A/B NPU lean ΣTD |
| [`stable_sign_192f_wots_pk_batch_npu_lean.sh`](stable_sign_192f_wots_pk_batch_npu_lean.sh) | stable Sign-192f · kN=24 WOTS_PK A/B NPU lean ΣTD |
| [`stable_sign_256f_wots_pk_batch_npu_lean.sh`](stable_sign_256f_wots_pk_batch_npu_lean.sh) | stable Sign-256f · kN=32/kLen=67 WOTS_PK A/B NPU lean ΣTD |
| [`sha2_npu_lean_taskdur.sh`](sha2_npu_lean_taskdur.sh) | SHA2 toy 单核 NPU lean ΣTD |
| [`sha2_hash_batch_npu_lean_taskdur.sh`](sha2_hash_batch_npu_lean_taskdur.sh) | SLH-DSA-SHA2 HashF Bridge 六参数 × batch=1/35 NPU lean ΣTD |

**同步纪律**：先 `agent_connect` → `CONNECT_OK` → 再 `sync_paths`。默认勿整仓 rsync、勿用平台 5 分钟 SSH 推仓。排除 `build/`、`OPPROF_*`、`thirdparty/`、本机 x86 host 二进制。

**勿再拆文件**：需要新能力先改上表已有脚本；一次性战役脚本用完后删除。

WebIDE / 配额背景：[`docs/engineering/HiDevLab-WebIDE操作手册.md`](../../docs/engineering/HiDevLab-WebIDE操作手册.md)。
