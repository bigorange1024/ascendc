# scripts/_retired — 已迁出的一次性 / 弃用脚本

> **不要**从这里再复制回活跃路径扩文件。需要复跑历史战役时到本目录取。
> 活跃入口见 [`../README.md`](../README.md)。

| 原路径 | 现路径 | 原因 |
|--------|--------|------|
| `scripts/append_cube_mldsa_customspec_howto.py` | `_retired/root/append_cube_mldsa_customspec_howto.py` | 一次性 howto 生成器，无活跃引用 |
| `scripts/audit-sim-log-hygiene.sh` | `_retired/root/audit-sim-log-hygiene.sh` | 无活跃引用 |
| `scripts/build_sim_stub_dump.sh` | `_retired/root/build_sim_stub_dump.sh` | 无活跃引用（桩逻辑已在 sim_env） |
| `scripts/enrich_stable_ops12_cn_comments.py` | `_retired/root/enrich_stable_ops12_cn_comments.py` | 一次性注释 enrich，已用完 |
| `scripts/patch_mldsa87_multi_inst.py` | `_retired/root/patch_mldsa87_multi_inst.py` | 一次性补丁脚本，已落地到树 |
| `scripts/vendor_mldsa87_incubating_aiv_ntt.sh` | `_retired/root/vendor_mldsa87_incubating_aiv_ntt.sh` | 一次性 vendor，无引用 |
| `scripts/scaffold_kem_aiv_multi_inst_decaps.py` | `_retired/root/scaffold_kem_aiv_multi_inst_decaps.py` | 脚手架已生成代码，保留归档 |
| `scripts/scaffold_kem_cube_multi_inst_decaps.py` | `_retired/root/scaffold_kem_cube_multi_inst_decaps.py` | 脚手架已生成代码，保留归档 |
| `scripts/scaffold_kem_encaps_aiv_multi_inst.py` | `_retired/root/scaffold_kem_encaps_aiv_multi_inst.py` | 脚手架已生成代码，保留归档 |
| `scripts/scaffold_kem_encaps_cube_multi_inst.py` | `_retired/root/scaffold_kem_encaps_cube_multi_inst.py` | 脚手架已生成代码，保留归档 |
| `scripts/sim_wsl_env.sh` | `_retired/root/sim_wsl_env.sh` | WSL 专用绕过；Cloud/真机走 sim_env.sh |
| `scripts/sim_wsl_shim.c` | `_retired/root/sim_wsl_shim.c` | 配合 sim_wsl_env |
| `scripts/sim_install_redirect.c` | `_retired/root/sim_install_redirect.c` | 配合 sim_wsl_env |
| `scripts/cannlab/remote_job_nohup.sh` | `_retired/cannlab/remote_job_nohup.sh` | 已弃用 stub（exit 1） |
| `scripts/cannlab/wait_and_run_1launch_hang.sh` | `_retired/cannlab/wait_and_run_1launch_hang.sh` | 历史 hang 诊断入口 |
| `scripts/cannlab/kem_combo_build_once_payload.sh` | `_retired/cannlab/kem_combo_build_once_payload.sh` | 仅被 wait_and_run 使用 |
| `scripts/cannlab/hang_observe_encaps_decaps.sh` | `_retired/cannlab/hang_observe_encaps_decaps.sh` | 历史 hang 观察，非现行入口 |
| `scripts/cannlab/run_stable_ops12_512_768_kem_rt_from_agent.sh` | `_retired/cannlab/run_stable_ops12_512_768_kem_rt_from_agent.sh` | 被 sync_then_run / 远端 taskdur 取代 |
| `scripts/cannlab/run_stable_ops12_512_768_npu_from_agent.sh` | `_retired/cannlab/run_stable_ops12_512_768_npu_from_agent.sh` | 被 sync_then_run / 远端 taskdur 取代 |
| `scripts/cannlab/run_stable_ops12_kem_rt_from_agent.sh` | `_retired/cannlab/run_stable_ops12_kem_rt_from_agent.sh` | 被 sync_then_run / 远端 taskdur 取代 |
| `scripts/cannlab/run_stable_ops12_npu10_from_agent.sh` | `_retired/cannlab/run_stable_ops12_npu10_from_agent.sh` | 被 sync_then_run / 远端 taskdur 取代 |
| `scripts/cannlab/incubating_ops12_npu10_taskdur.sh` | `_retired/cannlab/incubating_ops12_npu10_taskdur.sh` | incubating→stable 晋级战役已完结 |

## 政策

- 新脚本默认**禁止**再加平行入口；先改现有入口或写进本目录归档说明。
- HiDevLab / CANNLab 活跃面见上级 README。
| `scripts/promote_ops12_512_768_to_stable.sh` | `_retired/root/promote_ops12_512_768_to_stable.sh` | 512/768→stable 晋级已完结 |
| `scripts/npu_hang_rewrite_one_trip.sh` | `_retired/root/npu_hang_rewrite_one_trip.sh` | Encrypt hang 重写战役历史入口 |
| `scripts/sim_msprof_encaps_pipe.sh` | `_retired/root/sim_msprof_encaps_pipe.sh` | SIM pipe 专题，非日常入口 |
| `scripts/smoke_liboqs_kem_params.sh` | `_retired/root/smoke_liboqs_kem_params.sh` | 仅历史 qa 提及；日常用 ensure_host_arch / roundtrip |

