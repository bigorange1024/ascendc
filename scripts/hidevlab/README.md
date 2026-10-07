# scripts/hidevlab — HiDevLab（昇腾在线开发）辅助

与 GitCode CANNLab（`scripts/cannlab/`）**分开维护**。

**联机入口**：根目录 [`AGENTS.md`](../../AGENTS.md) → **HiDevLab**（正文 [`docs/engineering/HiDevLab联机操作说明.md`](../../docs/engineering/HiDevLab联机操作说明.md)）。本 README 不是联机入口。

| 文件 | 作用 |
|------|------|
| [`webide_start.sh`](webide_start.sh) | **人侧每次开机**：持久脚本 + userspace Tailscale + loopback sshd:2222 |
| [`hidevlab_ts.sh`](hidevlab_ts.sh) | Tailscale / sshd / serve（被 `webide_start.sh` 调用） |
| [`agent_connect.sh`](agent_connect.sh) | **Agent 侧**探活 / `--exec`（SOCKS；不可用时回退 `tailscale nc`） |
| [`materialize_ssh_key.sh`](materialize_ssh_key.sh) | `CANNLAB_SSH_KEY` 私钥格式兜底 |
| [`lib_ssh.sh`](lib_ssh.sh) | Agent 同步/远程命令公共库（`HIDEVLAB_SSH`、rsync 排除项） |
| [`sync_paths.sh`](sync_paths.sh) | **推荐**：增量同步指定子树（`--smoke-add-custom`） |
| [`sync_repo_via_bundle.sh`](sync_repo_via_bundle.sh) | git bundle → 远端 `/workspace/ascendc`（整 tip；体积大时慎用） |
| [`webide_boot.sh`](webide_boot.sh) | 配 CANN/`LD_LIBRARY_PATH`/设备号、可选体检、写 `/workspace/hidevlab_env.sh` |
| [`webide_recipe.sh`](webide_recipe.sh) | 打印可贴进 **WebIDE** 的真机配方（不 SSH） |

**同步纪律**：先 `agent_connect` CONNECT_OK → 再 `sync_paths`（默认勿整仓 rsync / 勿用平台 5 分钟 SSH 推仓）。排除 `build/`、`OPPROF_*`、`thirdparty/`、本机 x86 host 二进制。

WebIDE / 配额背景：[`docs/engineering/HiDevLab-WebIDE操作手册.md`](../../docs/engineering/HiDevLab-WebIDE操作手册.md)。
