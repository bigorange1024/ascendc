# 2026-11-02 · HiDevLab Ascend 950PR 新机 · Tailscale 装机与同 UX · 真机冒烟

关键字：**hidevlab-npu**（人侧未用 hidevlab-950）· **GLIBC_2.38** · CANN 9.1.0 · **x86_64→amd64** · pqc.py 小 batch FAIL

## 结论

950PR 联机**协议与 910B 完全相同**：`webide_start` → 贴 READY → `agent_connect`。  
权威正文已扩：[`docs/engineering/HiDevLab联机操作说明.md`](../../docs/engineering/HiDevLab联机操作说明.md) **§10**。  
推荐 `TS_HOSTNAME=hidevlab-950` / `HIDEVLAB_HOST=hidevlab-950`；**本台人贴 READY 用的是 `hidevlab-npu`**，Agent 以 **IP** 联机成功。

## 本台自检锁定（人侧 WebIDE 已贴回）

| 项 | 结果 | 动作 |
|----|------|------|
| `uname -m` | **x86_64** | Tailscale **必须** `tailscale_latest_amd64.tgz` |
| arm64 包 | 不适用本台 | **禁止**上传 `tailscale_latest_arm64.tgz` |
| `npu-smi` | NPU 0 Ascend950PR · Health OK | READY 后可 sync 探针 + 真机 `pqc.py` |
| `/workspace/user_data` | 尚无 | 先 `mkdir` 再上传 bootstrap+amd64 |

Agent **等 READY / `ts_ip` 再** `agent_connect`；本轮不连、不 commit/push。

## 仅有差异（相对 910B）

| 项 | 说明 |
|----|------|
| hostname | `hidevlab-950`（避与旧 `hidevlab-npu` 撞名） |
| 芯片 | Ascend 950PR · 镜像 CANN 9.1.0 |
| arch（本台） | **x86_64 → amd64**（非常见 A2 aarch64） |
| 冒烟 | `probe-f203-mlkem-batch-950` / `probe-f204-mldsa-batch-950` + `pqc.py`；**不是** `Ascend910B3` 的 `run.sh -r npu` |

## Agent 侧已备装机包

路径：`/opt/cursor/artifacts/hidevlab-950-bootstrap/`

| 文件 | 用途 |
|------|------|
| `hidevlab-bootstrap.tgz` | 4 个 hidevlab 脚本 |
| `tailscale_latest_amd64.tgz` | **本台必传** |
| `tailscale_latest_arm64.tgz` | 仅 aarch64 备用；本台勿用 |
| `人侧立即照做.md` / `README-装机清单.md` | 人侧最短路径（与 §10 对齐） |

## 人侧最短路径（可直接照做）

1. `mkdir -p /workspace/user_data`；上传 **`hidevlab-bootstrap.tgz` + `tailscale_latest_amd64.tgz`**（**不是** arm64）  
2. `tar xzf hidevlab-bootstrap.tgz -C /workspace/user_data && chmod +x …/*.sh`；`grep SOCK_DIR` 须见 `/tmp/hidevlab-ts`  
3. `HIDEVLAB_TS_LOG=/tmp/hidevlab_ts.log TS_HOSTNAME=hidevlab-950 TS_AUTHKEY=… bash /workspace/user_data/webide_start.sh`  
4. 贴 READY / `ts_hostname=hidevlab-950` / `ts_ip=100.…`（**勿贴 key**）  
5. Agent：`HIDEVLAB_HOST=hidevlab-950 bash scripts/hidevlab/agent_connect.sh` → sync 950 探针 → `pqc.py` 小 batch

Cloud Secret：`TAILSCALE_AUTHKEY`（reusable）+ `CANNLAB_SSH_KEY` **一般不用改**。

## 本机旁路（Cloud · 已完成）

- `scripts/install-cann-9.1-sidecar.sh` → `~/Ascend91` **装完**（toolkit + 950-ops；exit 0）  
- **未改**默认 `~/Ascend/cann` → 仍 `cann-9.0.0`  
- ABI：`rtFunctionGetMetaInfoSize` **PRESENT**（`nm`/`LD_DEBUG=bindings`：`libpqc_memory_npu.so` → `~/Ascend91/cann-9.1.0/lib64/libruntime.so`）  
- 对照：强制仅 9.0 `LD_LIBRARY_PATH` 仍 `undefined symbol: rtFunctionGetMetaInfoSize`  
- `prepare`：KEM encaps768 / DSA sign65 **绿**  
- `pqc.py test` 小 batch：本机无 `/dev/davinci*` → `FAILED`（`basic_string::_S_construct null not valid`，**非** ABI）  
- 激活：`source ~/Ascend91/cann/set_env.sh` 或探针内 `source ./use-cann91.sh`  
- 日志：`/opt/cursor/artifacts/pqc950-extract/cann91-install.log` · `kem-encaps-run-91.log` · `dsa-sign-run-91.log` · `lddebug*`

## 真机冒烟（READY 后 · Agent · 未 commit）

人贴：`ts_hostname=hidevlab-npu` · `ts_ip=100.107.12.124` · sshd `127.0.0.1:2222` · DevEnv_812368。

| 步 | 结果 |
|----|------|
| `HIDEVLAB_HOST=hidevlab-npu agent_connect` | **失败**（SOCKS 下 hostname）；Tailscale status 可见节点 |
| `HIDEVLAB_HOST=100.107.12.124` | **CONNECT_OK** · 远端 hostname=`1af4b1437662` |
| `sync_paths.sh` 两探针 + `scripts/hidevlab` | **SYNC_PATHS_OK** → `/workspace/ascendc` |
| `npu-smi` | NPU0 Ascend950PR Health **OK**；CANN=`/usr/local/Ascend/cann-9.1.0` |
| OS | Ubuntu **22.04.5** · glibc **2.35** · x86_64 |
| `prepare-one` encaps768 / sign65 | **PREPARED** |
| `pqc.py test` KEM encaps768 B=8 | **FAILED**：`GLIBC_2.38 not found`（`__isoc23_strtol`） |
| `pqc.py test` DSA sign65 B=8 | **FAILED**：同因 |

**根因**：预编译 Host（`runtime.tar.gz` 内 `pqc_*_npu_throughput_benchmark`）按 **glibc≥2.38** 构建；本 DevEnv 为 22.04/2.35。阻塞在 Host 启动，**未进** ACL/NPU。

**解阻选项**：上游重发 Ubuntu22 Host；换 Ubuntu24+ 镜像；或用仓内 `libascend_pqc_{mlkem,mldsa}_npu.a` 按上游链接配方在盒子上重链。

证据：`/opt/cursor/artifacts/hidevlab-*-950.log` · `AGENT_HANDOFF.md` · 两探针 `STATUS.md`。

## 隔离落地（同日 · 用户钉死「不要混在一起」）

| 决策 | 内容 |
|------|------|
| 方案 | 顶层 **`ascend950-tests/`** 物理隔离（否决：继续留在 `ascendc-tests/` 仅靠文档围栏） |
| 已迁 | `probe-f203-mlkem-batch-950` · `probe-f204-mldsa-batch-950` |
| CANN | 910=`~/Ascend/cann` 9.0；950=`~/Ascend91` 9.1（`scripts/ascend950/use-cann91.sh`） |
| 硬禁 | **禁止**并入 `examples/stable`；**禁止**与 `ascendc-tests`/graph-tests/library 混源 |
| 脚本 | `scripts/ascend950/{use-cann91,smoke-local,sync-and-smoke-hidevlab}.sh` |
| Git | **未** commit / push（等用户指令） |
