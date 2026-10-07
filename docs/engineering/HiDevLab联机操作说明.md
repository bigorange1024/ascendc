# HiDevLab 联机操作说明（现行唯一权威）

> **读者**：后续 Cursor Cloud / 本地 Agent，以及需要上机开门的人。  
> **范围**：只保留**当前可用**的联机方式与分工；历史踩坑只写「必须避开」的结论。  
> **最后验证**：2026-10-07 — 人侧 READY（`hidevlab-npu`=`100.66.15.100`）→ Agent `CONNECT_OK` → `add_custom` NPU `[SUCCESS]`。  
> **仓库脚本分支**：`cursor/hidevlab-connect-min-9099`（PR #24；合入 `main` 前 Agent 须从该分支取脚本）。  
> **Git 门禁**：无用户当次指令，禁止擅自开分支 / commit / push。

---

## 1. 现行架构（一句话）

```
人（WebIDE）跑 webide_start → 盒子 userspace Tailscale 上线 + 127.0.0.1:2222 sshd
        ↑ READY / ts_ip 贴聊天
Cursor Agent：本机 userspace Tailscale + SOCKS5 → SSH root@hidevlab-npu:2222
        → 上传代码 / 远程跑测 / 拉取结果
```

- 盒子 **无 `CAP_NET_ADMIN`** → 只能 `--tun=userspace-networking`。  
- Unix socket **不能**放在 `/workspace/user_data`（Gluster/NFS → `bind: permission denied`）→ 必须 `/tmp/hidevlab-ts/`。  
- Tailscale 静态包约 34MB：**只装一次到持久盘**；每次开机应 `skip download`，否则 WebIDE 终端易被拖死重启。  
- 平台「SSH直连」约 5 分钟失效 → **不是**日常主通道。

---

## 2. 前置条件

| 项 | 要求 |
|----|------|
| Cloud Secret | `TAILSCALE_AUTHKEY`（reusable；人侧/Agent 可共用） |
| Cloud Secret | `CANNLAB_SSH_KEY`（ed25519 私钥；缺头尾或被压成单行也可，Agent 用 `materialize_ssh_key.sh` 重建） |
| 盒子持久盘 | `/workspace/user_data/tailscale/bin/{tailscale,tailscaled}` 已存在且可执行 |
| 盒子脚本 | `/workspace/user_data/webide_start.sh` + `hidevlab_ts.sh`（含 `SOCK_DIR=/tmp/hidevlab-ts`） |
| Agent 仓库脚本 | `scripts/hidevlab/agent_connect.sh` + `materialize_ssh_key.sh`（来自 9099 或已合入的 main） |
| 真机设备号 | 单卡实例 **`ASCEND_DEVICE_ID=0`**（物理 davinciN ≠ ACL 逻辑号） |

默认：`ts_hostname=hidevlab-npu`，SSH 用户 `root`，端口 `2222`。

---

## 3. 人侧（WebIDE）——每次开机只做这些

### 3.1 日常开门（轻量，应无大下载）

```bash
# 推荐：日志写本地盘，避免 user_data 上 tee Bad file descriptor
HIDEVLAB_TS_LOG=/tmp/hidevlab_ts.log \
TS_AUTHKEY='tskey-auth-……' \
  bash /workspace/user_data/webide_start.sh
```

**成功必须同时满足：**

1. 日志有 `step1: binaries present, skip download`  
2. `tailscaled ok (sock=/tmp/hidevlab-ts/...)`  
3. `ts_ip=100.x`  
4. 打印 `===== READY =====`

然后把下面**整段贴回 Cursor 聊天**（**不要贴 TS_AUTHKEY**）：

```text
READY
ts_hostname=hidevlab-npu
ts_ip=100.x.x.x
```

或直接粘贴终端里的 `===== READY =====` 到 `webide_start done` 那一段。

### 3.2 一次性准备（仅 bin/脚本缺失时）

```bash
# bin 是否在持久盘
ls -la /workspace/user_data/tailscale/bin/tailscale \
      /workspace/user_data/tailscale/bin/tailscaled

# 脚本是否含 /tmp socket（必须有 SOCK_DIR）
grep -n 'SOCK_DIR\|tmp/hidevlab' /workspace/user_data/hidevlab_ts.sh | head -5
```

- **无 bin**：在能扛下载的环境装一次到 `/workspace/user_data/tailscale/bin/`（或本机下好 `tailscale_latest_arm64.tgz` 再拷入解压）。**不要**装到 `/workspace/tailscale`（overlay，重启易丢）。  
- **无 SOCK_DIR**：用 9099 仓库版覆盖 `hidevlab_ts.sh`，或对旧脚本把  
  `SOCK="$TS_HOME/run/tailscaled.sock"`  
  改成  
  `SOCK_DIR="${TS_SOCK_DIR:-/tmp/hidevlab-ts}"` + `SOCK="$SOCK_DIR/tailscaled.sock"`，  
  并保证 `mkdir` 含 `"$SOCK_DIR"`。

### 3.3 人侧不要做的事

- 每次开机重新 `curl` pkgs.tailscale.com（会炸终端）。  
- 跑 `/workspace/hidevlab_ts.sh`（根目录旧副本）；只用 `/workspace/user_data/` 下脚本。  
- 把 socket 指回 `user_data`。  
- 把 `TS_AUTHKEY` 贴进聊天 / 提交进 git。

---

## 4. Agent 侧——收到 READY 后立刻联机

### 4.1 触发条件（满足任一即视为门已开）

- 用户消息含 `===== READY =====` 且 `ts_ip=100.…`  
- 用户贴了 `ts_hostname` / `ts_ip` / `hidevlab_tailscale.env` 摘要  
- 用户明确说「已上线 / webide_start 好了」并给出 IP 或 hostname  

**未见到上述内容**：先请用户跑 §3.1，不要空转 `agent_connect` 报连不上。

### 4.2 取脚本（本仓）

```bash
# 优先：已在含脚本的工作树
test -x scripts/hidevlab/agent_connect.sh

# 若当前 main 还没有：从已有分支取到同目录（不擅自 git checkout -b）
mkdir -p /tmp/hidevlab-agent
git fetch origin cursor/hidevlab-connect-min-9099
git show origin/cursor/hidevlab-connect-min-9099:scripts/hidevlab/agent_connect.sh \
  > /tmp/hidevlab-agent/agent_connect.sh
git show origin/cursor/hidevlab-connect-min-9099:scripts/hidevlab/materialize_ssh_key.sh \
  > /tmp/hidevlab-agent/materialize_ssh_key.sh
chmod +x /tmp/hidevlab-agent/*.sh
# 以下示例用 AC=/tmp/hidevlab-agent ；脚本已在仓内则 AC=scripts/hidevlab
```

需要检出已有分支时：**必须用户当次明确说「检出 9099」**；禁止自行 `checkout -b`。

### 4.3 联机探活

```bash
# 用户给了别的 hostname 时：export HIDEVLAB_HOST=实际名
AC=scripts/hidevlab   # 或 /tmp/hidevlab-agent
HIDEVLAB_HOST="${HIDEVLAB_HOST:-hidevlab-npu}" bash "$AC/agent_connect.sh"
```

**通过**：输出 `CONNECT_OK` 与远端 hostname。  
脚本会：`materialize` 私钥 → 本机 userspace `tailscaled` + SOCKS `127.0.0.1:1055` → SSH `root@$HOST:2222`。

### 4.4 远程执行命令（通用）

```bash
HIDEVLAB_HOST="${HIDEVLAB_HOST:-hidevlab-npu}" \
  bash "$AC/agent_connect.sh" --exec '远端 bash 命令'
```

导出可复用 SSH（可选）：

```bash
eval "$(HIDEVLAB_HOST=hidevlab-npu bash "$AC/agent_connect.sh" --export)"
"${HIDEVLAB_SSH[@]}" 'hostname'
```

### 4.5 上传代码到盒子

盒子常无 git。Agent 在**本机已改好并保存**后，用 scp/ssh 推文件（经同一 SOCKS）：

```bash
# 私钥与 SOCKS 与 agent_connect 一致
KEY="${HIDEVLAB_KEY_FILE:-$HOME/.ssh/hidevlab}"
SOCKS="${HIDEVLAB_SOCKS:-127.0.0.1:1055}"
HOST="${HIDEVLAB_HOST:-hidevlab-npu}"
PROXY="nc -X 5 -x ${SOCKS} %h %p"

# 单文件
scp -o ProxyCommand="$PROXY" -o IdentitiesOnly=yes -i "$KEY" -P 2222 \
  本地路径 root@${HOST}:/workspace/ascendc/相对路径

# 或 ssh + 管道
ssh -o ProxyCommand="$PROXY" -o IdentitiesOnly=yes -i "$KEY" -p 2222 root@${HOST} \
  'cat > /workspace/ascendc/path/to/file' < 本地文件

# 整目录（示例）
scp -o ProxyCommand="$PROXY" -o IdentitiesOnly=yes -i "$KEY" -P 2222 -r \
  本地目录 root@${HOST}:/workspace/ascendc/目标父目录/
```

约定：

- 远端工程根：**`/workspace/ascendc`**（不要写进仅 overlay、重启即丢的路径当唯一副本）。  
- 大产物（`build/`、`OPPROF_*`）优先留在远端；需要时再按 §4.7 拉取。  
- **禁止**把 Secret / 私钥写入远端仓库树。

### 4.6 远端编译与测试（真机配方骨架）

```bash
HIDEVLAB_HOST="${HIDEVLAB_HOST:-hidevlab-npu}" bash "$AC/agent_connect.sh" --exec '
set +u
export PATH="/root/.local/bin:$PATH"
export PYTHONPATH="/root/.local/lib/python3.10/site-packages:${PYTHONPATH:-}"
export LD_LIBRARY_PATH=/usr/local/Ascend/driver/lib64:/usr/local/Ascend/driver/lib64/driver:/usr/local/Ascend/driver/lib64/common:${LD_LIBRARY_PATH:-}
source /usr/local/Ascend/cann/set_env.sh
export ASCEND_DEVICE_ID=0 CANNLAB=1 CMAKE_BUILD_JOBS="${CMAKE_BUILD_JOBS:-8}"

# —— 按任务改目录与命令 ——
cd /workspace/ascendc/ascendc-tests/add_custom
bash run.sh -r npu -v Ascend910B3
'
```

**已验证冒烟（2026-10-07）**：上式 `add_custom` → `[SUCCESS] output matches golden (Ascend910B3)`。  
若 `No module named numpy`：远端执行一次（持久在 `/root/.local`，同实例可复用）：

```bash
curl -fsSL -o /tmp/get-pip.py https://bootstrap.pypa.io/get-pip.py
python3 /tmp/get-pip.py --user
python3 -m pip install --user numpy
```

注意：

- `-v` 以 `npu-smi` 的 Name 为准（常见 `Ascend910B3`）。  
- `source set_env.sh` 前用 `set +u`，避免 unbound variable。  
- 多任务上板须串行；单卡不要并行多路 NPU。

### 4.7 拉取结果文件到 Agent 本机

```bash
KEY="${HIDEVLAB_KEY_FILE:-$HOME/.ssh/hidevlab}"
SOCKS="${HIDEVLAB_SOCKS:-127.0.0.1:1055}"
HOST="${HIDEVLAB_HOST:-hidevlab-npu}"
PROXY="nc -X 5 -x ${SOCKS} %h %p"
mkdir -p /opt/cursor/artifacts/hidevlab

# 单文件
scp -o ProxyCommand="$PROXY" -o IdentitiesOnly=yes -i "$KEY" -P 2222 \
  root@${HOST}:/workspace/ascendc/某路径/结果.log \
  /opt/cursor/artifacts/hidevlab/

# 小目录
scp -o ProxyCommand="$PROXY" -o IdentitiesOnly=yes -i "$KEY" -P 2222 -r \
  root@${HOST}:/workspace/ascendc/ascendc-tests/add_custom/output \
  /opt/cursor/artifacts/hidevlab/add_custom_output
```

或：

```bash
bash "$AC/agent_connect.sh" --exec 'cd /path && tar czf - output result.log' \
  > /opt/cursor/artifacts/hidevlab/bundle.tgz
```

向用户汇报时附上本地路径与关键日志尾部（SUCCESS/FAIL）。

---

## 5. 端到端检查清单

| # | 谁 | 动作 | 通过标准 |
|---|----|------|----------|
| 1 | 人 | §3.1 `webide_start` | `skip download` + `ts_ip=100.x` + READY |
| 2 | 人 | 贴 READY 摘要到聊天 | Agent 能读到 hostname/IP |
| 3 | Agent | §4.3 `agent_connect` | `CONNECT_OK` |
| 4 | Agent | §4.5 上传（若有改动） | 远端路径内容正确 |
| 5 | Agent | §4.6 跑测 | 任务约定关键字（如 `[SUCCESS]`） |
| 6 | Agent | §4.7 拉结果 | `/opt/cursor/artifacts/...` 有文件并可展示 |

---

## 6. 故障速查（现行）

| 现象 | 原因 | 处置 |
|------|------|------|
| WebIDE 下载时终端重启 | 重复拉 34MB 包 | 确认 `user_data/tailscale/bin` 在；须见 `skip download` |
| 假死在 step2，日志 `bind: permission denied` | socket 在 `user_data` | 脚本必须 `SOCK_DIR=/tmp/hidevlab-ts` |
| `tee: ... Bad file descriptor` | 往 user_data 写 log | `HIDEVLAB_TS_LOG=/tmp/hidevlab_ts.log`（可忽略，不挡入网） |
| Agent `连不上 :2222` | 人侧未 READY / sshd 掉了 | 请人重跑 §3.1 |
| `error in libcrypto` | Secret 格式被压坏 | 用 `materialize_ssh_key.sh`，勿改 Dashboard |
| `ModuleNotFoundError: numpy` | 镜像无 numpy | §4.6 get-pip + pip --user |
| `aclrtSetDevice` / 无效设备 | 用了物理卡号 | `ASCEND_DEVICE_ID=0` |
| SOCKS 偶发失败 | DERP 冷启动 | `agent_connect` 已重试；再跑一次 |

---

## 7. 相关路径（仓库内）

| 路径 | 用途 |
|------|------|
| **本文件** | **联机唯一权威说明** |
| `scripts/hidevlab/webide_start.sh` | 人侧一键开门 |
| `scripts/hidevlab/hidevlab_ts.sh` | userspace Tailscale + sshd + serve |
| `scripts/hidevlab/agent_connect.sh` | Agent 联机 / `--exec` |
| `scripts/hidevlab/materialize_ssh_key.sh` | 私钥格式兜底 |
| `scripts/hidevlab/CONNECT.md` | 超短入口指针 |

更长的环境/配额/WebIDE 配方背景见 `docs/engineering/HiDevLab-WebIDE操作手册.md`（不替代本文件的联机步骤）。
