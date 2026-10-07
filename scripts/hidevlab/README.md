# scripts/hidevlab

与 `scripts/cannlab/`（GitCode CANNLab）分开维护。

**联机怎么做**：只看仓库根 [`AGENTS.md`](../../AGENTS.md) 的 **HiDevLab** 一行。本目录 README **不是**联机入口，也不复述步骤。

| 文件 | 作用 |
|------|------|
| `webide_start.sh` | 人侧开门（CANN + Tailscale + sshd:2222；持久到 `user_data`） |
| `hidevlab_ts.sh` | Tailscale/sshd（被 `webide_start.sh` 调用） |
| `webide_boot.sh` | 仅 CANN / 设备号体检 |
| `webide_recipe.sh` | 打印可贴进 WebIDE 的配方（不 SSH） |
| `materialize_ssh_key.sh` | Secret 私钥格式兜底 |
| `agent_connect.sh` | Agent 侧探活 / `--exec` |
