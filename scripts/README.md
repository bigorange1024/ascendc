# scripts/ — 活跃脚本入口地图

> **政策**：禁止再堆平行入口。新需求先改现有脚本；一次性战役脚本用完后迁入 [`_retired/`](_retired/README.md)。  
> **真机两套环境分开**：`cannlab/`（GitCode CANNLab）≠ `hidevlab/`（昇腾 HiDevLab）。

## 人/Agent 最先碰的入口

| 场景 | 入口 |
|------|------|
| 换机 / Cloud 装依赖 | `clone-thirdparty.sh` → `build-liboqs.sh` |
| CANN 冒烟 | `verify-cann.sh` · `env.sh` · `runtime_env.sh` |
| SIM 环境 | `sim_env.sh`（由各 `run.sh` source） |
| 办公室 KEM↔liboqs | `stable_kem_liboqs_roundtrip.sh` |
| incubating ML-DSA↔liboqs | `incubating_mldsa_liboqs_roundtrip.sh` |
| **CANNLab 开机交测** | `cannlab/sync_then_run_from_agent.sh`（先 `sync_repo_via_bundle.sh`） |
| **HiDevLab 人侧开机** | `hidevlab/webide_start.sh`（`TS_AUTHKEY=…`） |
| **HiDevLab Agent 联机** | `hidevlab/agent_connect.sh` → `sync_paths.sh`（增量） |
| RG 可视化 | `rg_viz.py` · `check_rg_dag.py` |

联机长文：根目录 [`AGENTS.md`](../AGENTS.md) → HiDevLab / CANNLab 链接。目录细则：[`hidevlab/README.md`](hidevlab/README.md)、[`docs/engineering/CANNLab接入与远程驱动.md`](../docs/engineering/CANNLab接入与远程驱动.md)。

## 目录分工

| 路径 | 职责 | 勿做 |
|------|------|------|
| `scripts/*.sh` / `*.py` | 本机/Cloud 构建、golden、roundtrip、NPU 套件 | 再加「几乎一样」的第 N 个 roundtrip 包装 |
| `scripts/cannlab/` | Tailscale → CANNLab 同步与远端作业 | `git pull`；空转 `agent_link_keepalive` |
| `scripts/hidevlab/` | WebIDE 开机 + Agent SOCKS/`tailscale nc` + 增同步 | 用平台 5 分钟 SSH 推整仓 |
| `scripts/_retired/` | 已用完的一次性/弃用脚本 | 复制回活跃面扩文件 |
| `scripts/local_etc/` | 本地 CANN 安装信息样例 | — |

## cannlab/ 活跃面（精简后）

| 文件 | 作用 |
|------|------|
| `lib_ssh.sh` · `which_npu.sh` | SSH/SOCKS 公共库、选机 |
| `agent_bootstrap.sh` · `agent_watchdog.sh` | 远端入网 / 空闲停机 |
| `agent_link_keepalive.sh` | **默认拒绝**（须 `CANNLAB_ALLOW_KEEPALIVE=1`） |
| `sync_repo_via_bundle.sh` · `sync_then_run_from_agent.sh` | **主路径**：bundle 同步 + 交测 |
| `remote_job.sh` · `run_npu_ab_nohup.sh` | 远端作业提交/轮询 |
| `kem_*fullchip*` · `dsa87_*` · `dsa_cube_*` | 现行 NPU 矩阵 payload |
| `stable_ops12_*` · `ops12_npu30_*` | Ops12 真机 taskdur / RT |
| `run_mldsa_liboqs_rt_from_agent.sh` · `incubating_mldsa_liboqs_rt_npu.sh` | ML-DSA liboqs RT 上机 |

## hidevlab/ 活跃面

见 [`hidevlab/README.md`](hidevlab/README.md)。人侧：`webide_start` → `hidevlab_ts`〔+ 可选 `webide_boot`〕。Agent 侧：`agent_connect` → `sync_paths`（推荐）/ `sync_repo_via_bundle`。

## 构建产物（勿提交）

`liboqs_*_ref` 二进制由 `build_liboqs_*.sh` 生成，已在 `.gitignore`。源码 `*.c` 保留。

## 清理约定

1. 引用图为 0、且非 Python 同目录 import 的脚本 → 迁 `_retired/`。  
2. 战役完结（晋级/hang 专题/一次性 scaffold）→ 迁 `_retired/`，历史 qa 路径可过期。  
3. 禁止再新增 `run_*_from_agent.sh` 平行副本；扩展 `sync_then_run_from_agent.sh` 的 `JOB=` 即可。
