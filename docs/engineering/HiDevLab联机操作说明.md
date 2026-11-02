# HiDevLab 联机操作说明

> **Agent 唯一入口**：根目录 [`AGENTS.md`](../../AGENTS.md) 顶部的 **HiDevLab** 一行 → 打开本文。  
> 其它文件（HANDOFF、`scripts/hidevlab/README`、WebIDE 手册、INDEX）**不得**再充当联机入口或复述全套步骤。  
> **读者**：Cursor Agent + 上机开门的人。正文覆盖：日常联机、**新干净主机装机**、上传 / 测试 / 拉结果。  
> **最后验证**：2026-10-07 — READY（`hidevlab-npu`=`100.66.15.100`）→ `CONNECT_OK` → `add_custom` NPU `[SUCCESS]`。  
> **950PR 装机包**：`/opt/cursor/artifacts/hidevlab-950-bootstrap/`（见 **§10**）。  
> **Git**：无用户当次指令，禁止擅自开分支 / commit / push。

**Agent 分流（读完本行再往下）**：

| 用户情况 | Agent 动作 |
|----------|------------|
| 已有配好的主机，贴了 READY / `ts_ip` | → **§3–§4** 日常联机（910B：`hidevlab-npu`；950：`hidevlab-950`） |
| **新申请 Ascend 950PR / CANN 9.1** 干净主机 | → **§10**（UX 与 910B 相同；仅 hostname / 冒烟不同） |
| **新申请 / 重建 / 干净云主机**（910B 等） | → **§9** 装机，装完再走 §3–§4 |
| 只要短时救急 | → **§8**（约 5 分钟，不可长期） |

---

## 0. 两条通道怎么选（先读）

| 通道 | 寿命 | 用途 | Agent 默认 |
|------|------|------|------------|
| **A. Tailscale + 盒子内 sshd:2222**（本文 §3–§4） | 人侧 READY 后可持续到实例关机 / `tailscaled` 退出 | 日常联机、上传、长测、拉结果 | **是** |
| **B. 平台「SSH直连」**（本文 §8） | 跳板命令约 **5 分钟**有效；超时即废 | 人/Agent **短时救急**（改一把脚本、看一眼环境）；**不可长期使用** | **否**（仅用户当场贴出新命令时考虑） |

**硬规则**：不要把平台 SSH直连当 Agent 长会话或日常主通道；需要可重复上机干活 → 走通道 A。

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

### 3.2 脚本或 bin 缺失

若只是旧主机丢了文件：按 **§9.3–§9.5** 补脚本 / 静态包后重跑 §3.1。  
整机是新申请的干净环境：从 **§9** 完整走一遍。

### 3.3 人侧不要做的事

- 每次开机重新 `curl` pkgs.tailscale.com（会炸终端）。  
- 跑 `/workspace/hidevlab_ts.sh`（根目录旧副本）；只用 `/workspace/user_data/` 下脚本。  
- 把 socket 指回 `user_data`。  
- 把 `TS_AUTHKEY` 贴进聊天 / 提交进 git。

---

## 4. Agent 侧——收到 READY 后立刻联机

### 4.0 机时纪律（2026-10-14 用户钉死）

云 NPU **配额紧、连上不易、一停可能掉线/重启丢资源**。因此：

1. **事先列好实验计划**（正确性 → lean ΣTD → 满核…），写入 HANDOFF / 脚本，不要边做边问。  
2. **CONNECT_OK 后不停顿连跑**：同步代码 → 跑完整计划 → 写 STATUS/产物 → 本地 commit；**不要**中途停下来问「要不要继续 / 下一步做哪个」。  
3. **例外才停**：真卡死（编译/栈爆/设备丢失）、安全违规、或用户当次明确叫停。  
4. 连不上时：有界重试 + 记阻塞；**勿用长串诊断问答消耗人侧窗口**；人侧贴 READY/自检即可。  
5. 一气呵成链示例：`scripts/hidevlab/slhdsa_batch_e2e_npu_chain.sh`（corr + lean，含满核 `N=40`）。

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

**顺序**：§4.3 `CONNECT_OK` 之后再推码。通道用 Tailscale SSH（`agent_connect`；本机无 SOCKS 时脚本会回退 `tailscale nc`）。**不要**用平台 5 分钟 SSH 做整仓同步。

**推荐（增量子树）**：

```bash
# 冒烟所需最小集
bash scripts/hidevlab/sync_paths.sh --smoke-add-custom

# 或显式路径
bash scripts/hidevlab/sync_paths.sh ascendc-tests/某探针 scripts/hidevlab
```

**可选（git bundle，远端对齐 tip）**：

```bash
bash scripts/hidevlab/sync_repo_via_bundle.sh
# 成功判据：远端 git rev-parse HEAD == 本地 tip → SYNC_OK=<sha>
```

底层仍可用同一 ProxyCommand 手推单文件（`eval "$(bash scripts/hidevlab/agent_connect.sh --export)"` 后 `"${HIDEVLAB_SSH[@]}"` / scp）。

约定：

- 远端工程根：**`/workspace/ascendc`**（不要把 overlay 当唯一副本；bundle 落盘可用 `/workspace/user_data/sync/`）。  
- **禁止整仓硬推**；排除 `build/`、`OPPROF_*`、`input/`/`output/` 大 bin、`thirdparty/`、**本机 x86 host 二进制**（盒子 aarch64，见 `lib_ssh.sh` 排除表）。  
- 同步后先对关键文件 `sha256sum`（或 `git rev-parse HEAD`）再跑测。  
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
cd /workspace/ascendc/examples/add_custom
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
  root@${HOST}:/workspace/ascendc/examples/add_custom/output \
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

**已有配好主机**（日常）：

| # | 谁 | 动作 | 通过标准 |
|---|----|------|----------|
| 1 | 人 | §3.1 `webide_start` | `skip download` + `ts_ip=100.x` + READY |
| 2 | 人 | 贴 READY 摘要到聊天 | Agent 能读到 hostname/IP |
| 3 | Agent | §4.3 `agent_connect` | `CONNECT_OK` |
| 4 | Agent | §4.5 上传（若有改动） | 远端路径内容正确 |
| 5 | Agent | §4.6 跑测 | 任务约定关键字（如 `[SUCCESS]`） |
| 6 | Agent | §4.7 拉结果 | `/opt/cursor/artifacts/...` 有文件并可展示 |

**新干净主机**：先完成 **§9.7**，再走本表 1–6。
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
| `platform authorization denied` | 平台 SSH直连跳板票过期（~5min） | 重新点「SSH直连」拿新命令，或改走 §3 Tailscale |
| 平台 SSH 连上后过一会儿又断 | 跳板 token 过期，非会话空闲策略单独问题 | **勿依赖**；改走通道 A |

---

## 7. 相关路径（仓库内）

| 路径 | 用途 |
|------|------|
| [`AGENTS.md`](../../AGENTS.md) | **唯一联机入口**（指向本文） |
| **本文件** | 联机正文 |
| `scripts/hidevlab/*.sh` | 实现脚本（目录 README 非入口） |

WebIDE 配额/镜像等背景：[`HiDevLab-WebIDE操作手册.md`](HiDevLab-WebIDE操作手册.md)（非联机入口；SSH 以本文 §8 为准）。
---

## 8. 平台「SSH直连」（约 5 分钟 · 仅短时救急）

HiDevLab 控制台 **连接 → SSH直连** 会给出类似：

```text
ssh -J jt_<id>:<短时token>@<跳板主机>:2234 root@<容器IP>
连接密码: <密码>
```

### 8.1 性质（必须记住）

| 事实 | 含义 |
|------|------|
| 跳板命令约 **5 分钟**有效 | **临时性**，不可当作长期 / 可复用连接 |
| 超时常见报错 | `platform authorization denied` |
| 连接密码寿命通常长于跳板 token | 仍须每次用**新** `-J …` 命令；密码**禁止**写入 Git / Secret 仓库树 |
| 与通道 A 的关系 | 这是**另一条路**：不经 Tailscale、不经 `agent_connect.sh`；**不能**代替 READY 后的日常联机 |

**适用**：人要立刻改盒子上某个文件、Agent 在 Tailscale 未开门时做一次极短探活、排障看一眼 `npu-smi`。  
**不适用**：长测、反复 scp、Cloud Agent 默认工作流、指望「连上一次用一小时」。

### 8.2 人侧怎么开

1. 控制台确认实例已启动，进入 **连接 → SSH直连**。  
2. 复制平台给出的 **完整** `ssh -J …` 与「连接密码」（若有）。  
3. 若给 Agent 用：把**整条 ssh 命令**贴进聊天（可打码跳板 host 中部，但须保证可执行）；**不要**把密码提交进仓库。  
4. 用完即弃；需要再连 → **重新点 SSH直连**拿新命令（旧命令过期作废）。

### 8.3 Agent / 本机短时用法

仅当用户**当场**贴出未过期的 `ssh -J …` 时再执行；接到命令后应尽快用完。

```bash
# 交互（本机终端；密码按平台提示输入，勿回显进日志仓库）
ssh -J 'jt_<id>:<token>@<跳板>:2234' root@<容器IP>

# 非交互跑一条（密码若必需，用 SSHPASS 仅内存、不写文件；优先请用户改用通道 A）
# ssh -J '…' root@<容器IP> 'hostname; npu-smi info | head'
```

注意：

- **不要**把跳板 token / 连接密码写入 `~/.ssh/config` 当长期条目，也**不要**固化成仓库脚本默认。  
- Agent **默认不**维护 `~/.ssh/hidevlab_jump_*` 一类长期依赖。  
- 若 5 分钟内做不完：停手，请用户跑 §3.1 开 Tailscale（通道 A），再按 §4 联机。  
- 通道 A 的 SSH（`root@hidevlab-npu:2222` + SOCKS）**不是**本节约 5 分钟的平台票；二者勿混称「SSH直连」。

### 8.4 与通道 A 对照

| | 平台 SSH直连（§8） | Tailscale sshd（§3–§4） |
|--|-------------------|-------------------------|
| 入口 | 控制台临时 `-J` 命令 | `webide_start` → READY |
| 端口/目标 | 跳板 → 容器公网/集群 IP，平台定 | `hidevlab-npu:2222`（tailnet） |
| 鉴权 | 跳板 token（~5min）+ 连接密码 | `CANNLAB_SSH_KEY`（materialize） |
| Agent 脚本 | 无专用脚本；粘贴即用 | `agent_connect.sh` |
| 日常 | **否** | **是** |

---

## 9. 新干净云主机：装机与配置（让通道 A 仍可用）

用户新申请 / 重建了一台 **空的** HiDevLab 开发环境时，Agent **不得**假设 `user_data` 里已有脚本或 Tailscale bin。  
目标：在新主机上装到与现网相同的联机面，之后仍用 §3（人 READY）+ §4（`agent_connect`）。

### 9.0 Agent 何时进入本节

用户出现任一表述即走本节（**先于**空转 `agent_connect`）：

- 「新申请了环境 / 新主机 / 干净镜像 / 重建 DevEnv」  
- WebIDE 里没有 `/workspace/user_data/webide_start.sh`  
- 首次跑 `webide_start` 因下载失败 / 终端被拖死  

Agent 职责：**逐步给出可粘贴命令** → 核对用户回传日志 → 全部勾选后再按 §4 联机。  
**不要**一次甩出整章；按 9.1 → 9.7 分步，每步等用户回贴关键输出。

### 9.1 创建环境（人 · 控制台，一次性）

指导用户在 https://hidevlab.huawei.com/ **在线开发 → 创建环境**，锁定：

| 项 | 选择 |
|----|------|
| 算力 | **A2** |
| 镜像 | **CANN 9.1.0, ubuntu**（要 `ccec`；勿选 Torch/Triton 专用镜像） |
| 规格 | **1 NPU · 算子调测** |
| 状态 | **运行中** 后再进 **连接 → WebIDE** |

说明给用户：空闲约 1h 会关机；`/workspace` 有容量上限；联机脚本与 Tailscale bin 必须落在 **`/workspace/user_data/`**（持久），勿只放 `/workspace/` overlay。

### 9.2 Cloud 侧通常不用改（Agent 自检）

| 项 | 说明 |
|----|------|
| `TAILSCALE_AUTHKEY` | 须为 **reusable**；新旧主机共用同一把即可 |
| `CANNLAB_SSH_KEY` | 与 `hidevlab_ts.sh` 写入的 `authorized_keys` 公钥配对；**一般不必换** |
| Agent 本机脚本 | 仍用仓内 `scripts/hidevlab/agent_connect.sh`（或 §4.2 从 9099 取出） |

若 AuthKey 是一次性且已被旧机用尽 → 请用户在 Tailscale Admin 新开 **reusable** key，更新 Secret / 人侧 `TS_AUTHKEY`，再继续。

### 9.3 把联机脚本落到新主机（人 · WebIDE）

新机常 **无本仓、且访问不了 github.com**。按可用性选一条路（Agent 按用户反馈选）：

**路径 G（git 可用）** — 用户回贴 `git ls-remote` 或 clone 成功时用：

```bash
mkdir -p /workspace/user_data
cd /workspace
# 分支以仓内已有为准；合入 main 前常用：
git clone --branch cursor/hidevlab-connect-min-9099 --single-branch \
  https://github.com/bigorange1024/ascendc.git ascendc
cp -f /workspace/ascendc/scripts/hidevlab/{webide_start,hidevlab_ts,webide_boot,materialize_ssh_key}.sh \
  /workspace/user_data/
chmod +x /workspace/user_data/*.sh
grep -n SOCK_DIR /workspace/user_data/hidevlab_ts.sh | head -3
```

**路径 P（无 git · 推荐）** — Agent 在 Cloud 上打包脚本，经 **§8 平台 SSH直连（5 分钟内做完）** 或让用户用 WebIDE 上传：

```bash
# —— Agent 本机执行 ——
mkdir -p /tmp/hidevlab-bootstrap
git fetch origin cursor/hidevlab-connect-min-9099
for f in webide_start.sh hidevlab_ts.sh webide_boot.sh materialize_ssh_key.sh; do
  git show "origin/cursor/hidevlab-connect-min-9099:scripts/hidevlab/$f" \
    > "/tmp/hidevlab-bootstrap/$f"
done
chmod +x /tmp/hidevlab-bootstrap/*.sh
tar czf /tmp/hidevlab-bootstrap.tgz -C /tmp/hidevlab-bootstrap .
# 再：平台 SSH 5min 内 scp 到盒子，或把 base64 贴给用户解码
```

用户在 WebIDE（或短时 SSH）落盘：

```bash
mkdir -p /workspace/user_data
# 若收到 tgz：
tar xzf hidevlab-bootstrap.tgz -C /workspace/user_data
chmod +x /workspace/user_data/*.sh
# 验收：必须能看到 SOCK_DIR=/tmp/hidevlab-ts
grep -n 'SOCK_DIR\|tmp/hidevlab' /workspace/user_data/hidevlab_ts.sh | head -5
```

**通过标准**：`/workspace/user_data/` 下四个 `.sh` 可执行，且 `hidevlab_ts.sh` 含 `SOCK_DIR`（socket 在 `/tmp`，不是 `user_data`）。

### 9.4 预装 Tailscale 静态包（人 · 强烈建议）

新机若现场 `curl pkgs.tailscale.com`，WebIDE 终端极易卡死重启。Agent 应优先指导 **预放包**：

```bash
# 在能上网的机器（笔记本 / Agent 若出网正常）：
arch=arm64   # HiDevLab A2 常见 aarch64；若 uname -m 为 x86_64 则用 amd64
curl -fL -o tailscale_latest_${arch}.tgz \
  "https://pkgs.tailscale.com/stable/tailscale_latest_${arch}.tgz"
# 拷到盒子：/workspace/user_data/tailscale_latest_${arch}.tgz
```

用户在 WebIDE 确认：

```bash
uname -m
ls -la /workspace/user_data/tailscale_latest_*.tgz \
      /workspace/user_data/tailscale/bin/tailscale \
      /workspace/user_data/tailscale/bin/tailscaled 2>/dev/null || true
```

有 tgz 即可；首次 `webide_start` 会解压到 `/workspace/user_data/tailscale/bin/`。  
**禁止**只装到 `/workspace/tailscale`（重启易丢）。

### 9.5 首次开门（人 · 必须出 READY）

```bash
HIDEVLAB_TS_LOG=/tmp/hidevlab_ts.log \
TS_AUTHKEY='tskey-auth-……' \
  bash /workspace/user_data/webide_start.sh
```

可选（首次想顺带体检 CANN / NPU）：

```bash
BOOT=1 HIDEVLAB_TS_LOG=/tmp/hidevlab_ts.log \
TS_AUTHKEY='tskey-auth-……' \
  bash /workspace/user_data/webide_start.sh
```

**成功标准（与 §3.1 相同）**：`skip download` 或成功 extract → `tailscaled ok (sock=/tmp/...)` → `ts_ip=100.x` → `===== READY =====`。  
用户把 READY 摘要贴回聊天（**勿贴 TS_AUTHKEY**）。

**hostname 冲突**：默认 `TS_HOSTNAME=hidevlab-npu`。若旧主机仍在线占用同名，指导用户二选一：

1. 关掉旧环境再开新机；或  
2. 新机用  
   `TS_HOSTNAME=hidevlab-npu2 TS_AUTHKEY='…' bash /workspace/user_data/webide_start.sh`  
   并告诉 Agent：之后 `HIDEVLAB_HOST=hidevlab-npu2`。

### 9.6 工程树与跑测依赖（人 / Agent）

| 目标 | 做法 |
|------|------|
| 代码在 `/workspace/ascendc` | git 可用则 clone（§9.3 路径 G）；否则 §4 联机成功后由 Agent **scp/rsync 上传** |
| CANN / 设备号 | 镜像自带 toolkit；跑测前 `ASCEND_DEVICE_ID=0`；`-v` 以 `npu-smi` Name 为准（常见 `Ascend910B3`） |
| numpy | 若 `gen_data` 报缺：按 §4.6 `get-pip.py --user` + `pip install --user numpy`（落在 `/root/.local`，同实例可复用） |

Agent 在新机第一次联机成功后，建议立刻跑冒烟：

```bash
# CONNECT_OK 之后
HIDEVLAB_HOST="${HIDEVLAB_HOST:-hidevlab-npu}" \
  bash scripts/hidevlab/agent_connect.sh --exec '
set +u
export PATH="/root/.local/bin:$PATH"
export PYTHONPATH="/root/.local/lib/python3.10/site-packages:${PYTHONPATH:-}"
export LD_LIBRARY_PATH=/usr/local/Ascend/driver/lib64:/usr/local/Ascend/driver/lib64/driver:/usr/local/Ascend/driver/lib64/common:${LD_LIBRARY_PATH:-}
source /usr/local/Ascend/cann/set_env.sh
export ASCEND_DEVICE_ID=0
cd /workspace/ascendc/examples/add_custom && bash run.sh -r npu -v Ascend910B3
'
```

（若代码尚未上传：先 §4.5 推 `add_custom` 最小树，再跑。）

### 9.7 新机验收清单（Agent 勾选）

| # | 检查 | 通过 |
|---|------|------|
| 1 | 控制台环境运行中 + WebIDE 可开终端 | 是 |
| 2 | `/workspace/user_data/{webide_start,hidevlab_ts}.sh` 且含 `SOCK_DIR` | 是 |
| 3 | `tailscale/bin` 或预放 `tailscale_latest_*.tgz` | 是 |
| 4 | 人侧 READY + `ts_ip=100.x` 已贴聊天 | 是 |
| 5 | Agent `agent_connect` → `CONNECT_OK` | 是 |
| 6 | （建议）`add_custom` NPU `[SUCCESS]` | 是 |

全部勾选后，该新机与旧机一样走 **§3 日常开门 + §4 联机干活**；无需改 Agent 连接协议。

### 9.8 Agent 对用户的话术模板（可直接贴）

```text
你这台是新/干净主机，需要先装联机面（一次），之后还是：你跑 webide_start → 贴 READY → 我 agent_connect。

请按顺序做，每步把终端关键输出贴回来（不要贴 TS_AUTHKEY）：
1) 确认 WebIDE 已开；uname -m；ls /workspace/user_data
2) 按我给你的命令把 4 个 hidevlab 脚本放到 /workspace/user_data/（并 grep SOCK_DIR）
3) 把 tailscale_latest_<arch>.tgz 放到 /workspace/user_data/（避免现场大下载）
4) HIDEVLAB_TS_LOG=/tmp/hidevlab_ts.log TS_AUTHKEY='你的key' bash /workspace/user_data/webide_start.sh
5) 看到 ===== READY ===== 后，把 ts_hostname / ts_ip 贴回来

若旧机还在用 hidevlab-npu，请先关机，或新机用 TS_HOSTNAME=hidevlab-npu2。
```

---

## 10. Ascend 950PR（CANN 9.1）— UX 与 910B 完全相同

**协议不变**：人侧 `webide_start` → 贴 READY → Agent `agent_connect`。  
脚本同一套：`scripts/hidevlab/{webide_start,hidevlab_ts,webide_boot,agent_connect,materialize_ssh_key}.sh`。  
与 910B 的**仅有差异**见下表；日常步骤与 §3 / §4 **同形**。

| 项 | 910B（旧） | 950PR（新） |
|----|------------|-------------|
| Tailscale hostname | `hidevlab-npu`（默认） | **`hidevlab-950`**（推荐，避撞名） |
| Agent | `HIDEVLAB_HOST=hidevlab-npu` | **`HIDEVLAB_HOST=hidevlab-950`** |
| 芯片 / 镜像 | Ascend910B* · 常见 CANN 9.0 | **Ascend 950PR · CANN 9.1.0 ubuntu** |
| 首次冒烟 | `examples/add_custom` · `run.sh -r npu -v Ascend910B3` | **`ascend950-tests/probe-f20*-batch-950`** · `pqc.py`（**不是** 910B `run.sh`；与 `examples/stable` **隔离**） |
| Cloud Secret | 同：`TAILSCALE_AUTHKEY` + `CANNLAB_SSH_KEY` | **一般不用改** |

### 10.1 人侧 · 新机一次装机（WebIDE）

装机包已在 Agent 本机备好：`/opt/cursor/artifacts/hidevlab-950-bootstrap/`  
（`hidevlab-bootstrap.tgz` · `tailscale_latest_amd64.tgz` · `tailscale_latest_arm64.tgz` · `人侧立即照做.md`）

**本台 950PR 自检已锁定（2026-11-02）**：`uname -m`=**`x86_64`** → **必须**上传 **`tailscale_latest_amd64.tgz`**。  
**禁止**对本机用 `tailscale_latest_arm64.tgz`（那是 aarch64 / 旧 A2 路径）。  
`npu-smi`：`NPU 0 Ascend950PR` · Health OK → 联机 READY 后即可 sync 探针并在真机跑 `pqc.py`。

**步骤（与 §9 同形，hostname 换成 950）**：

1. WebIDE 自检（本台已确认 x86_64 + 无 user_data；若重开实例再贴一次）：
   ```bash
   uname -m   # 本台期望：x86_64
   npu-smi info -l 2>/dev/null | head -20
   ls -la /workspace/user_data 2>/dev/null || echo 'no user_data yet'
   ```
2. 把 **`hidevlab-bootstrap.tgz` + `tailscale_latest_amd64.tgz`** 上传到 `/workspace/user_data/`  
   （其它 950 若 `uname -m`=`aarch64` 才换 arm64；**本台固定 amd64**）。
3. 落盘脚本并验收 `SOCK_DIR`：
   ```bash
   mkdir -p /workspace/user_data
   tar xzf /workspace/user_data/hidevlab-bootstrap.tgz -C /workspace/user_data
   chmod +x /workspace/user_data/*.sh
   grep -n 'SOCK_DIR\|tmp/hidevlab' /workspace/user_data/hidevlab_ts.sh | head -5
   ```
   **必须**看到 `SOCK_DIR=…/tmp/hidevlab-ts`。
4. 首次开门（**务必**设 hostname；Tailscale 静态包须为 **amd64**）：
   ```bash
   HIDEVLAB_TS_LOG=/tmp/hidevlab_ts.log \
   TS_HOSTNAME=hidevlab-950 \
   TS_AUTHKEY='（reusable key，勿贴聊天）' \
     bash /workspace/user_data/webide_start.sh
   ```
   可选：加 `BOOT=1` 顺带体检 CANN/NPU。
5. 见 `===== READY =====` 后，把下面贴回 Cursor（**勿贴 AuthKey**）：
   ```text
   READY
   ts_hostname=hidevlab-950
   ts_ip=100.x.x.x
   ```

### 10.2 人侧 · 日常开门（装机完成后每次开机）

与 §3.1 **完全相同**，只换 hostname：

```bash
HIDEVLAB_TS_LOG=/tmp/hidevlab_ts.log \
TS_HOSTNAME=hidevlab-950 \
TS_AUTHKEY='…' \
  bash /workspace/user_data/webide_start.sh
```

成功标准同 §3.1：`skip download`（或本地 tgz extract）+ `tailscaled ok (sock=/tmp/...)` + `ts_ip=100.x` + READY。  
再贴同一 READY 模板。

### 10.3 Agent 侧 · 收到 READY 后

与 §4 **同形**：

```bash
# 1) 联机
HIDEVLAB_HOST=hidevlab-950 bash scripts/hidevlab/agent_connect.sh
# → CONNECT_OK

# 2) 同步 950 探针（最小树；路径在 ascend950-tests/，勿再用 ascendc-tests/）
HIDEVLAB_HOST=hidevlab-950 bash scripts/hidevlab/sync_paths.sh \
  ascend950-tests/probe-f203-mlkem-batch-950 \
  ascend950-tests/probe-f204-mldsa-batch-950 \
  scripts/ascend950 \
  scripts/hidevlab
# 或一键：HIDEVLAB_HOST=hidevlab-950 bash scripts/ascend950/sync-and-smoke-hidevlab.sh

# 3) 远端冒烟（950 · CANN 9.1；勿用 Ascend910B3 run.sh）
HIDEVLAB_HOST=hidevlab-950 bash scripts/hidevlab/agent_connect.sh --exec '
set +u
export PATH="/root/.local/bin:$PATH"
export PYTHONPATH="/root/.local/lib/python3.10/site-packages:${PYTHONPATH:-}"
export LD_LIBRARY_PATH=/usr/local/Ascend/driver/lib64:/usr/local/Ascend/driver/lib64/driver:/usr/local/Ascend/driver/lib64/common:${LD_LIBRARY_PATH:-}
source /usr/local/Ascend/cann/set_env.sh
export ASCEND_DEVICE_ID=0 CANNLAB=1 ASCENDC_TRACK=ascend950
cd /workspace/ascendc/ascend950-tests/probe-f203-mlkem-batch-950
bash run.sh prepare
python3 pqc.py test ML-KEM encaps --parameter 768 --batch 8 \
  --output-dir /tmp/kem-encaps-950-smoke
'
```

ML-DSA 同理：`ascend950-tests/probe-f204-mldsa-batch-950` · `pqc.py test ML-DSA sign --parameter 65 --batch 8 …`。

### 10.4 硬禁（与 910B 相同 + 950 补充）

- 勿 `apt install tailscale` / 内核 TUN / `tailscale up --ssh`  
- 勿把 socket 指到 `user_data`（须 `/tmp/hidevlab-ts`）  
- 勿每次开机从 pkgs.tailscale.com 大下载（须见 `skip download` 或本地 tgz）  
- 勿把 `TS_AUTHKEY` 贴进聊天 / 提交进 git  
- **950 冒烟勿套** `run.sh -r npu -v Ascend910B3`；用本仓 `ascend950-tests/probe-f20*-batch-950` + `pqc.py`（**勿**与 `examples/stable` 混源）

### 10.5 验收清单（950 新机）

| # | 谁 | 动作 | 通过 |
|---|----|------|------|
| 1 | 人 | 上传 bootstrap + **`tailscale_latest_amd64.tgz`** → `user_data`（本台 x86_64） | 文件在；**不是** arm64 |
| 2 | 人 | `tar` + `grep SOCK_DIR` | socket 在 `/tmp/hidevlab-ts` |
| 3 | 人 | `TS_HOSTNAME=hidevlab-950` · `webide_start` | READY + `ts_ip=100.x` |
| 4 | 人 | 贴 READY 摘要 | Agent 可读 hostname/IP |
| 5 | Agent | `HIDEVLAB_HOST=hidevlab-950 agent_connect` | `CONNECT_OK` |
| 6 | Agent | sync 950 探针 + `pqc.py` 小 batch（真机 NPU 0 已 Health OK） | 任务约定关键字 |

全部勾选后，该机与旧 910B 一样走 **§10.2 日常开门 + §10.3 联机干活**。
