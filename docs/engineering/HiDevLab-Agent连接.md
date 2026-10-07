# HiDevLab — 其他 Cursor Agent 如何连服务器

> **给 Cloud / 本地 Cursor Agent 读的短文**。HiDevLab **WebIDE 里常无可用 git**，人侧不靠 `git pull`；  
> **Agent 侧在 Cursor 机器上可以 `git pull` / `git fetch` 本仓库拿到脚本。**  
> 完整背景见 [`HiDevLab-WebIDE操作手册.md`](HiDevLab-WebIDE操作手册.md) §7.1。  
> **最后刷新**：2026-10-07（增补「用户反馈 READY 后 Agent 应对」；add_custom NPU 冒烟已通）

---

## 0. 分工（先看清）

| 谁 | 在哪 | 做什么 |
|----|------|--------|
| **人** | HiDevLab **WebIDE 终端** | 每次开机跑 `webide_start.sh`（盒子常 **不能 git**，脚本应在 `/workspace/user_data/`）→ 把 **READY / env 摘要**贴回聊天 |
| **Agent** | Cursor Cloud / 本机（本仓库） | 见到 READY 后**自动** `agent_connect.sh` 联机，再跑用户要的远程命令；**不要**让人再下 Tailscale 大包 |

两套 Secret（Dashboard，**reusable**）：

| Secret | 谁用 |
|--------|------|
| `TS_AUTHKEY` / `TAILSCALE_AUTHKEY` | 人侧入网 + Agent 侧入网（可同一把 reusable key） |
| `CANNLAB_SSH_KEY` | **仅 Agent** SSH 私钥（缺头尾 / 被压成单行也没关系，脚本会重建） |

默认节点名：`hidevlab-npu` · 端口：`2222` · 用户：`root`

---

## 0.1 用户反馈「服务器已连上 / READY」时 —— Agent 必做（强制）

人侧成功标志（任一即可当作「门已开」）：

- 聊天里出现 `===== READY =====` 且 `ts_ip=100.…`
- 贴了 `hidevlab_tailscale.env`（含 `ts_hostname` / `ts_ip`）
- 口头说「已上线 / webide_start 好了」并给出 `ts_ip` 或 hostname

**Agent 收到后立刻：**

```bash
# 1) 确保本仓有连接脚本（未合入 main 时）
git fetch origin cursor/hidevlab-connect-min-9099
# 已在该分支则跳过 checkout；无用户开分支指令时可用 git show 落到 /tmp 再跑（见下）

# 2) 联机探活（默认 hidevlab-npu；人以给了别的 ts_hostname 则导出 HIDEVLAB_HOST）
bash scripts/hidevlab/agent_connect.sh
# 或（不切分支时）：
#   git show origin/cursor/hidevlab-connect-min-9099:scripts/hidevlab/agent_connect.sh > /tmp/agent_connect.sh
#   git show origin/cursor/hidevlab-connect-min-9099:scripts/hidevlab/materialize_ssh_key.sh > /tmp/materialize_ssh_key.sh
#   chmod +x /tmp/agent_connect.sh /tmp/materialize_ssh_key.sh
#   # 把 materialize 与 agent_connect 放同目录后：
#   HIDEVLAB_HOST=hidevlab-npu bash /tmp/agent_connect.sh

# 3) 用户若要跑用例，再 --exec（示例：add_custom 冒烟）
bash scripts/hidevlab/agent_connect.sh --exec '
  set +u
  export PATH="/root/.local/bin:$PATH"
  export PYTHONPATH="/root/.local/lib/python3.10/site-packages:${PYTHONPATH:-}"
  export LD_LIBRARY_PATH=/usr/local/Ascend/driver/lib64:/usr/local/Ascend/driver/lib64/driver:/usr/local/Ascend/driver/lib64/common:${LD_LIBRARY_PATH:-}
  source /usr/local/Ascend/cann/set_env.sh
  export ASCEND_DEVICE_ID=0 CANNLAB=1 CMAKE_BUILD_JOBS=8
  cd /workspace/ascendc/ascendc-tests/add_custom
  bash run.sh -r npu -v Ascend910B3
'
```

**Agent 禁止：**

- 让人再跑「首次下载 Tailscale」流程（bin 应已在 `/workspace/user_data/tailscale/bin/`；应见 `skip download`）
- 把 Unix socket 指回 `user_data`（必 `/tmp/hidevlab-ts/`）
- 未开门（无 READY）就报「连不上」而不先核对人侧是否跑了 `webide_start`
- 真机用例用物理卡号当 `ASCEND_DEVICE_ID`（单卡实例必须 `0`）

**通过标准：**

| 步 | 标准 |
|----|------|
| 探活 | `CONNECT_OK` + 远端 hostname |
| add_custom 冒烟 | `[SUCCESS] output matches golden (Ascend910B3)`（2026-10-07 已通；缺 numpy 时先 `get-pip.py --user` + `pip install --user numpy`） |

---

## 1. 人侧（WebIDE，每次开机一条）

盒子 **不要依赖 git**。首次把脚本拷进持久盘后，以后只跑持久盘副本：

```bash
# —— 首次（若仓库树碰巧在 /workspace/ascendc 且已有脚本）——
TS_AUTHKEY='tskey-…' bash /workspace/ascendc/scripts/hidevlab/webide_start.sh

# —— 之后（推荐；overlay 重启也不丢）——
TS_AUTHKEY='tskey-…' bash /workspace/user_data/webide_start.sh
```

成功标志：打印 `===== READY =====`，有 `ts_ip=100.…`，`sshd` 在 `127.0.0.1:2222`。  
把摘要文件贴给 Agent（**勿贴 TS_AUTHKEY**）：

- `/workspace/user_data/hidevlab_tailscale.env`

只起网络、不配 CANN：`SKIP_BOOT=1 TS_AUTHKEY='…' bash /workspace/user_data/webide_start.sh`

---


## 1.1 盒子无 git：如何更新脚本

仓库改了之后，**不要指望 WebIDE `git pull`**。任选：

1. **Cursor Agent 连上后推文件**（推荐，通了之后）：
   ```bash
   bash scripts/hidevlab/agent_connect.sh --exec 'mkdir -p /workspace/user_data'
   # 再 scp/ssh 把 webide_start.sh hidevlab_ts.sh 拷到 /workspace/user_data/
   ```
2. **WebIDE 里新建文件**：把仓库里 `scripts/hidevlab/webide_start.sh`、`hidevlab_ts.sh` 内容粘贴保存到 `/workspace/user_data/`，`chmod +x`。
3. 若盒子能访问 GitHub raw（少见）：
   ```bash
   # 示例；分支名按实际
   base=https://raw.githubusercontent.com/bigorange1024/ascendc/cursor/hidevlab-connect-min-9099/scripts/hidevlab
   curl -fsSL "$base/webide_start.sh" -o /workspace/user_data/webide_start.sh
   curl -fsSL "$base/hidevlab_ts.sh"   -o /workspace/user_data/hidevlab_ts.sh
   chmod +x /workspace/user_data/*.sh
   ```

## 2. 其他 Agent（Cursor 上拉取本仓后执行）

```bash
# 在 Cursor Agent 的仓库根（可以 git）
git fetch origin cursor/hidevlab-connect-min-9099
git checkout cursor/hidevlab-connect-min-9099
# 或已合入 main 后：git pull

bash scripts/hidevlab/agent_connect.sh
# 跑远程命令：
bash scripts/hidevlab/agent_connect.sh --exec 'hostname; npu-smi info | head'
```

脚本自动：

1. `materialize_ssh_key.sh` 从 `CANNLAB_SSH_KEY` 重建合法私钥 → `~/.ssh/hidevlab`  
2. 本机 **userspace** `tailscaled` + `up`（`TAILSCALE_AUTHKEY` / `TS_AUTHKEY`）  
3. 经 SOCKS `127.0.0.1:1055` SSH 到 `root@hidevlab-npu:2222`

覆盖主机名（若人侧改了 `TS_HOSTNAME`）：

```bash
HIDEVLAB_HOST=实际hostname bash scripts/hidevlab/agent_connect.sh
```

导出可复用 SSH 数组：

```bash
eval "$(bash scripts/hidevlab/agent_connect.sh --export)"
"${HIDEVLAB_SSH[@]}" 'echo OK'
```

---

## 3. 等价手写（排障）

```bash
bash scripts/hidevlab/materialize_ssh_key.sh ~/.ssh/hidevlab
# …确保本机 userspace tailscaled 已 up …
ssh -o ProxyCommand="nc -X 5 -x 127.0.0.1:1055 %h %p" \
    -o StrictHostKeyChecking=accept-new -o IdentitiesOnly=yes \
    -i ~/.ssh/hidevlab -o ConnectTimeout=25 -o ConnectionAttempts=3 \
    -p 2222 root@hidevlab-npu 'echo OK'
```

---

## 4. 连不上 / 人侧「跑着不动」时

### 4.1 WebIDE 跑 `webide_start.sh` 停住

多半是下面两类之一：

**A. Unix socket 建在 `user_data`（Gluster/NFS）上 → `bind: permission denied`**  
脚本会空等 socket，看起来像「停住」。**必须把 socket 放到 `/tmp/hidevlab-ts/`**（本地盘）。新版 `hidevlab_ts.sh` 已如此；若盒子上还是旧脚本，在 WebIDE 执行：

```bash
# 一键把盒子上的 hidevlab_ts.sh 改成用 /tmp socket（无需 git）
sed -i 's|SOCK="$TS_HOME/run/tailscaled.sock"|SOCK_DIR="${TS_SOCK_DIR:-/tmp/hidevlab-ts}"\nSOCK="$SOCK_DIR/tailscaled.sock"|' \
  /workspace/user_data/hidevlab_ts.sh
# 若 sed 没改到，直接导出：
#   跑之前加：  export TS_SOCK_DIR=/tmp/hidevlab-ts
```

更好：向 Agent 再开一条短时 SSH，让 Agent 把整文件覆盖上去。

**B. 首次下载** `pkgs.tailscale.com`（盒子出网差会无限转圈；新脚本有 **90s 超时**）。

```bash
# 1) 先 Ctrl-C 停掉旧进程；拉最新脚本到持久盘后再跑（见下「更新脚本」）
# 2) 看卡在哪一步（应不断刷 [日期] stepN: …）
tail -f /workspace/user_data/hidevlab_ts.log

# 3) 出网不行：在能上网的机器下载静态包，拷进盒子后重跑
#    arch: aarch64→arm64, x86_64→amd64
curl -fL -o tailscale_latest_arm64.tgz \
  https://pkgs.tailscale.com/stable/tailscale_latest_arm64.tgz
# 拷到盒子：/workspace/user_data/tailscale_latest_arm64.tgz
TS_AUTHKEY='…' bash /workspace/user_data/webide_start.sh
```

`webide_start.sh` **默认 `SKIP_BOOT=1`**（不起 npu-smi）；要顺带配 CANN 用 `BOOT=1`。

### 4.2 Agent 连不上

1. **人侧没跑 / sshd 掉了** → WebIDE 再跑 `webide_start.sh`  
2. **tailnet 无 hidevlab-npu / offline** → 同上  
3. **Agent 缺 Secret** → `TAILSCALE_AUTHKEY`、`CANNLAB_SSH_KEY`  
4. **`error in libcrypto`** → 勿改 Dashboard；用带 `materialize_ssh_key.sh` 的分支  
5. **hostname 不对** → 看人贴的 `ts_hostname=`，设 `HIDEVLAB_HOST`

多 Agent **可同时 SSH**；真机上板建议串行，避免抢同一张卡。

---

## 5. 相关路径（仓库内）

| 路径 | 角色 |
|------|------|
| [`scripts/hidevlab/webide_start.sh`](../../scripts/hidevlab/webide_start.sh) | 人侧一键开机 |
| [`scripts/hidevlab/agent_connect.sh`](../../scripts/hidevlab/agent_connect.sh) | Agent 侧一键连接 |
| [`scripts/hidevlab/materialize_ssh_key.sh`](../../scripts/hidevlab/materialize_ssh_key.sh) | 私钥格式兜底 |
| [`scripts/hidevlab/README.md`](../../scripts/hidevlab/README.md) | 目录说明 |
| 本文件 | **Agent 开任务先读这一页** |
