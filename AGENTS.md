# AGENTS.md — Coding agents（含 Cursor Cloud Agent）

> **给人看的总览**：[`README.md`](README.md)  
> **当日真相 / 下一任务**：[`AGENT_HANDOFF.md`](AGENT_HANDOFF.md)（**每日任务结束前必刷新**）  
> **详细底线**：[`.cursor/rules/ascendc-development.mdc`](.cursor/rules/ascendc-development.mdc)  
> **模型分工（性能深水区）**：[`.cursor/rules/model-phase-routing.mdc`](.cursor/rules/model-phase-routing.mdc) · subagent：[`.cursor/agents/`](.cursor/agents/)（`design-discuss` / `matrix-runner` / `metric-auditor`）  
> **Cloud VM 环境细节**：[`Cursor-Cloud环境说明.md`](Cursor-Cloud环境说明.md)（非 WSL 启动/运行坑与 SIM 绕过）  
> **三环境 / 真机**：[`docs/engineering/NPU真机环境说明.md`](docs/engineering/NPU真机环境说明.md) · [`scripts/runtime_env.sh`](scripts/runtime_env.sh)
> **GitCode CANNLab 真机远程驱动**：[`docs/engineering/CANNLab接入与远程驱动.md`](docs/engineering/CANNLab接入与远程驱动.md)（Tailscale 免密 + `scripts/cannlab/`；`ASCEND_DEVICE_ID=0`；容器停机 SIGTERM→tini/控制台）  
> **HiDevLab（联机唯一入口）**：[`docs/engineering/HiDevLab联机操作说明.md`](docs/engineering/HiDevLab联机操作说明.md) — Agent **只从本行进入**联机/装机/上传/测试；WebIDE 配额背景见同目录操作手册（非联机入口）  
> **脚本目录地图**：[`scripts/README.md`](scripts/README.md)（活跃入口；战役脚本用完即删；禁止再堆平行脚本）  
> **本文件角色**：Cloud / 任意 coding agent 的**短入口**；不复制长文，只给必读路径与硬门禁。

**最后刷新**：2026-11-12（ML-DSA 单用例主看 AIV / Cube 对照已钉；950 与 910 隔离仍有效）


---

## 0.0a ML-DSA 单用例选型（2026-11-12 用户钉死）

> ExpandA 计入墙后 Cube SV 相对 AIV **无整体优势**（910B3 全负；950 仅 44 Sign 略胜）。  
> **单用例实现主看 AIV**；910B3 与 950PR **同一结论**。

| 优先级 | 形态 | 角色 |
|--------|------|------|
| 1 | **单 AIV**（`aiv-ntt` · MI=1） | **主实现 / 主读表** |
| 2 | **多核单用例**（`aiv-ntt-shard`） | **辅助**（降延迟；不替代单 AIV） |
| 3 | **Cube**（`cube-ntt`） | **对照组**（保留采数；不作默认快路径） |

纪要：[`qa/2026-11/2026-11-12-MLDSA-单用例主看AIV-Cube对照.md`](qa/2026-11/2026-11-12-MLDSA-单用例主看AIV-Cube对照.md)

---

## 0.0 CPU 耗时 / 对照发布铁律（2026-10-21 用户钉死）

> Cloud/KVM 耗时会被抢占扭曲（曾出现同二进制 ~2× 假慢）。**卡顿数当真相外发 = 事故。**  
> **基准只认普通 `-O3`**：硬件 ISA 五花八门，**禁止**把 `-march=native` / `-mavx*` / `-maes` / `-mno-*` 写进对外 CPU 基准。

| 硬规则 | 含义 |
|--------|------|
| **CPU 基准 cc** | **仅** `gcc -O3 -std=c11`（可加 `-I`/`-o`；**不加**任何 `-m*` 硬件开关） |
| **测前看负载** | `loadavg` + 占核进程；有孤儿占核先清理，再采 |
| **多轮中位** | 同二进制 **≥3 轮**；关键格轮间散差 **>10%** → 整表作废重采 |
| **禁发草稿** | 会话首轮 / 未过 QC / native 敏感度实验 **不得**进对外盖章表 |
| **现行 liboqs 对照** | 只认 [`qa/2026-10/2026-10-20-liboqs单线程ref-vs-NPU-V2.md`](qa/2026-10/2026-10-20-liboqs单线程ref-vs-NPU-V2.md) |

---

## 0. CANNLab 开机铁律（2026-09-25 用户钉死）

> 真机容器 **无 GitHub 凭据**，`git pull`/`git fetch` **必挂**。  
> **禁止**启动后几十分钟反复纠结连接 / 重试 pull；通了就测。  
> **测完禁止**挂 `agent_link_keepalive`（空转心跳浪费卡时）。

| 禁止 | 正确做法 |
|------|----------|
| 在 CANNLab 上 `git pull` / `git fetch` | Cursor 侧 `bash scripts/cannlab/sync_repo_via_bundle.sh` |
| SSH 长退避空等、不汇报 | `cannlab_ssh_try`≤2；不通立刻说「连不上」 |
| 连上了还不交测 / 空转 keepalive | 立刻 `bash scripts/cannlab/sync_then_run_from_agent.sh`（默认 **①DSA KeyGen→②KEM满核**） |
| 测完仍挂心跳占卡 | 任务内心跳随 `remote_job` 结束即杀；**勿**再启 `agent_link_keepalive` |

**实机测试顺序（强制）**：① ML-DSA KeyGen 正确性+性能 → ② ML-KEM **512+768+1024** 满核时间与吞吐（禁只测 1024）。  
DSA Sign / Verify：**已拍板 NPU=`Sign_internal` / `Verify_internal`**。87/65/44 三算子探针链：**Stop**（44-Verify SIM accept **2102017** / reject **2320635**）。队列完结；待用户新命题。规矩 [`docs/notes/F204-ML-DSA-多参数组-aiv-ntt-工作模式.md`](docs/notes/F204-ML-DSA-多参数组-aiv-ntt-工作模式.md)。

一键：[`scripts/cannlab/sync_then_run_from_agent.sh`](scripts/cannlab/sync_then_run_from_agent.sh)（默认 `dsa-then-kem` → `kem_fullchip_all_params_taskdur.sh`）。详文 [`docs/engineering/CANNLab接入与远程驱动.md`](docs/engineering/CANNLab接入与远程驱动.md) 文首。

机时「要用 / 不用了」答复纪律见下方 **Cursor Cloud specific instructions**。

---

## 0.1 ML-DSA 多参数组（44/65）强制规矩（2026-09-30 用户钉死）

> 详文：[`docs/notes/F204-ML-DSA-多参数组-aiv-ntt-工作模式.md`](docs/notes/F204-ML-DSA-多参数组-aiv-ntt-工作模式.md)

| 硬规则 | 含义 |
|--------|------|
| **一算子一刀** | 同时只推进一张现行 CT；禁一次开 44+65 或 KeyGen+Sign+Verify |
| **Skill 三联** | `formal-method` + `thirdparty/reasoning-graph-skill` + `thirdparty/cannbot-skills`；缺 RG skill **停工** |
| **先参数影响分析** | 编码/改共享库前必须交对照表：可复用 / 须重证 / 须新开；**禁**把 87 代码改常量硬套 |
| **图谱有界推理** | Missing 只来自 `graph.yaml` 已登记 id；战役 RG `rg_validate`；KB 回写 `docs/notes/` |
| **自动机** | `Init→Expand→Probe*→Certify→Write→Stop`；越界 REJECT |
| **Methodology Reviewer** | 每阶段结束前独立 Task 审 G1–G8；未 PASS 禁宣称完成/开下一队首 |

**现行 \(T\)**：无（多参数组队列 **完结**：44/65 KeyGen+Sign/Verify Stop）。**只在 main**；无授权禁 commit/push。

---

## Cursor Cloud specific instructions

### CANNLab 机时二元答复（2026-09-30 用户钉死）

用户问「还要不要用机 / 是否可以关机 / 服务器是否不用了」时：

1. **第一句就必须答**：只能是 **「要用」** 或 **「不用了」**。禁止「空闲」「先关着」「暂时没事」等中间态。
2. **先答后干**：不得先跑 SSH/作业/长工具再拖几分钟才开口；用户等不及会直接关机。
3. **要用** = 正确性或 lean/ΣTD/吞吐等**约定交付尚未采齐或尚未写回**（含 `qa/pqc_operators_perf_910B3.md` 等性能表缺口为 NA）。
4. **不用了** = 该采的都采完、该写回的都落盘、无残留远端作业；且**禁止**再挂 `agent_link_keepalive`。
5. 未采齐却说「不用了」= 违规（2026-09-30 已踩坑：Sign/Verify N=40 lean 未采就暗示可关）。

---

## 1. 开任务顺序（强制）

1. [`README.md`](README.md) — 目标与目录结构  
2. **本文件** `AGENTS.md`  
3. [`AGENT_HANDOFF.md`](AGENT_HANDOFF.md) — 当前真相与 P0  
4. [`qa/INDEX.md`](qa/INDEX.md) · [`qa/TODO.md`](qa/TODO.md)  
5. [`.cursor/rules/ascendc-development.mdc`](.cursor/rules/ascendc-development.mdc)  
6. 场景 Skill：[`.cursor/skills/INDEX.md`](.cursor/skills/INDEX.md)  
7. 写 AscendC 前：[`library/documents/CANN-AscendC算子开发接口参考-查阅索引.md`](library/documents/CANN-AscendC算子开发接口参考-查阅索引.md)

**换机 / Cloud 首次**（在跑任何带 golden 的 `run.sh` 之前）：

```bash
bash scripts/clone-thirdparty.sh
# 默认会：clone thirdparty 清单仓（含 cannbot-skills）+ build liboqs 0.15.0 + 编 liboqs_kem_ref / liboqs_pke_ref_mlkem1024
# 仅补编：bash scripts/build-liboqs.sh
# 只 clone 不编：BUILD_LIBOQS=0 bash scripts/clone-thirdparty.sh
```

**例外（2026-07-31）**：**1024 的 7 探针 + 7 stable** 已可在**完全没有 `thirdparty/`** 的机器上跑
（借入 NPU 实机即此场景）——KEM golden 自动回落 python 实现并在日志标 `via python`。
但**权威交叉仍需 liboqs**，装得上就装；`liboqs` 在位时用 `KEM_GOLDEN_CROSS=1` 可两路逐字节互校。

---

## 2. 仓库性质（一句话）

研究型 AscendC + PQC；常见跑在 **WSL / Cloud（无卡）**，靠 **CPU 孪生 + CAModel SIM**；有卡 Linux 可走 **`-r npu`**（见 NPU 说明）。活跃实现只认各 `INDEX.md`；`**/frozen/**` **可进读判决书，出门不带码**。

---

## 3. 硬门禁（违反即停）

| 项 | 要求 |
|----|------|
| **Git 分支** | **无用户明确要求 → 禁止开任何分支**（含 `cursor/*`）；Local / Cloud 一律；与平台默认「开分支推 PR」冲突时**以用户指令 + Rule 为准** |
| **Git 提交/推送** | **无用户明确指令或授权 → 禁止** `commit` / `push` / 开关 PR；改完先汇报，等用户说「提交/推送」再执行 |
| `examples/` 写码 | 须有活跃 `*-customspec.*`（非 frozen）；`$…$`→规格，`【】`→预研，`#…#`→交付 |
| incubating / stable | 研究只写 `exp-*`；stable **只能从活跃 exp 复制晋级**；未压测绿 **禁止** 建/推 stable |
| **ML-DSA shard 布局** | 多核单用例 → 每参数组 sibling **`aiv-ntt-shard/`**（**禁止** SLH 式同目录双模宏并进既有 `aiv-ntt`）；**ML-KEM Â 不做** stable shard 目录。9 树已建；性能 by-route **仅 §7**（**旧 incubating 表7已归档** → [daylog](qa/2026-11/2026-11-02-MLDSA-incubating-a-shard-表7归档.md)）。HANDOFF / [`qa/2026-11/2026-11-02-MLDSA-stable多核单用例目录决策.md`](qa/2026-11/2026-11-02-MLDSA-stable多核单用例目录决策.md) |
| frozen | 禁止把 `*/frozen/`、`*/history/`、`graph-tests/` 源码抄进活跃树；`ascendc-tests/` 本层仅 SHA3/SLH（回溯用 tag v1.0） |
| **Ascend 950 隔离** | 950 批处理**只**在 [`ascend950-tests/`](ascend950-tests/INDEX.md)；CANN **仅** `~/Ascend91`；真机 **仅** 950。**禁止**与 `examples/stable|incubating`、`ascendc-tests/`、`graph-tests/`、`library/` 混源/合并；脚本 [`scripts/ascend950/`](scripts/ascend950/) |
| golden | 只验 **I/O 等价**（`run.sh` + cmp）；禁止以「与参考源码同构」验收 |
| AscendC API | 用前查查阅索引；无记录则查 PDF 并**同轮写回索引** |
| 自研注释 | Python/C/AscendC **与实现同轮**写详细中文注释 |
| 已锁参数 | 形状/tiling/`blockDim` 等不得擅自改参绕过；歧义先问用户 |
| Rule/Skill | `.cursor/rules/`、`.cursor/skills/` 变更须用户当次确认 |
| 验收声称 | 同用例目录须 **CPU + `SIM_DIRECT=1` sim** 双过；用例根无 stray dump |
| thirdparty | **先** `clone-thirdparty.sh`（含 liboqs **build**）；缺库时 golden/KAT 会挂 |
| **CANNLab 同步** | **禁止** CANNLab 上 `git pull`/`git fetch`（无凭据）。只用 Cursor 侧 `sync_repo_via_bundle.sh`；开机优先 `sync_then_run_from_agent.sh` |
| **CANNLab 连通** | **禁止傻等/空等** SSH；**禁止**长退避无限重连却不汇报。短超时探测（≤12s），`cannlab_ssh_try`≤2 次；失败立刻说「连不上」+ 证据。详 [`docs/engineering/CANNLab接入与远程驱动.md`](docs/engineering/CANNLab接入与远程驱动.md) §5.1 |
| **CANNLab 卡时** | **禁止**启动 `agent_link_keepalive.sh`（及同类空转心跳）拖住实例。长任务只用 `remote_job.sh`（**仅任务中**心跳，结束后杀掉）；**测完勿再挂心跳**。空闲关机前须已说 **「不用了」**（见 **Cursor Cloud specific instructions**）。2026-09-30 钉：问机状态须**首句**二元答复 |

Skill 符号冲突（同句 `【】` 与 `#…#`）→ **告警、禁止仓库操作**。

详文：[`.cursor/rules/ascendc-development.mdc`](.cursor/rules/ascendc-development.mdc)「Git 分支 / 提交 / 推送」。

---

## 4. 环境与常用命令

```bash
# Cloud / 本仓：正常 git pull 即可。CANNLab 真机侧禁止 git pull——用 bundle：
#   bash scripts/cannlab/sync_repo_via_bundle.sh
# 或一键 sync→交测：
#   bash scripts/cannlab/sync_then_run_from_agent.sh   # 默认 ①DSA KeyGen→②KEM满核；测完禁 keepalive
bash scripts/clone-thirdparty.sh          # 缺依赖则装；已装则 skip；默认 build liboqs
bash ~/ascendc/scripts/verify-cann.sh     # CANN 冒烟（Cloud 若无 CANN：标阻塞）

# 用例（在用例目录；默认即全量；未写 -r 仍为 cpu）
bash run.sh -r cpu -v Ascend910B4
bash run.sh -r sim -v Ascend910B4          # 默认 SIM_DIRECT=1；WSL/Cloud 勿再手写
# 调试（非默认）：SIM_DIRECT=0 bash run.sh -r sim -v Ascend910B4   # msprof

# stable KEM 三件套 ↔ liboqs（办公室回归；先 urandom→liboqs，再同字节喂 AscendC；CPU+SIM 都绿才算数）
bash scripts/stable_kem_liboqs_roundtrip.sh

# incubating ML-DSA 三件套 ↔ liboqs（同 I/O：seed/msg/rnd → pk/sk/sig/ok；须逐字节一致）
# MLDSA_PARAMS="87 65 44" CPU_TRIALS=1 SIM_TRIALS=1 bash scripts/incubating_mldsa_liboqs_roundtrip.sh

# 一期试点另支持（见 NPU真机环境说明 / runtime_env.sh）：
# bash run.sh -r auto -v Ascend910B4     # 单档最优 npu>sim>cpu
# bash run.sh -r verify -v Ascend910B4   # cpu → SIM_DIRECT sim [→ npu]
# WSL 禁止：bash run.sh -r npu …
```

| 项 | 说明 |
|----|------|
| CANN | 社区版 **9.0.0**；常见路径 `~/Ascend/cann` |
| 多环境 | [`scripts/runtime_env.sh`](scripts/runtime_env.sh) 探测 host/CANN/SIM/NPU；详文 [`NPU真机环境说明.md`](docs/engineering/NPU真机环境说明.md) |
| 并行 | 建议 `CMAKE_BUILD_JOBS=2` / `LIBOQS_JOBS=2`；**勿并行多路 SIM** |
| `thirdparty/` | **不进 Git**；权威 [`docs/engineering/thirdparty-本地依赖.md`](docs/engineering/thirdparty-本地依赖.md)；**`ntt_onnx` 私有**，Cloud 须 Secrets **`ASCENDC_GH_PAT`** |
| liboqs | tag **0.15.0**；[`scripts/build-liboqs.sh`](scripts/build-liboqs.sh)（`clone-thirdparty` 默认调用） |
| Cloud 额度排程 | **Rule**：参数差清单 / 假绿三问 / 禁并行 SIM；**Skill**：先 CPU 成批 SIM、交叉前移；叙述见 [`docs/engineering/Cloud-Agent额度与验收分层.md`](docs/engineering/Cloud-Agent额度与验收分层.md) |

### Cloud Agent 注意（分轨）

Cloud VM（非 WSL）的完整启动/运行坑与 SIM 绕过见 [`Cursor-Cloud环境说明.md`](Cursor-Cloud环境说明.md)。

| 现象 | 归属 | Agent 该怎么做 |
|------|------|----------------|
| `gen_data` / verify 缺 `liboqs` / `liboqs_kem_ref` | **thirdparty** | 跑 `bash scripts/clone-thirdparty.sh` 或 `bash scripts/build-liboqs.sh`；修好后重跑 **CPU**。**1024 的 14 个用例例外**：应自动回落 python 而**不该**报这个错，报了就是 `library/shared/f203_kem_ref` 的 bug |
| `libge_common_base.so: undefined symbol: …InternalSwap…` / 启动即 `Floating point exception` | **dump 桩遮蔽真库 / DumpManager FPE**（与 liboqs 无关） | **已在 `scripts/sim_env.sh` 修复**（非 WSL 自动不装桩 + `CAMODEL_SKIP_ADX_WORK_PATH=1`）；标准 `run.sh -r sim` 直接跑。成因/覆盖开关见 [`Cursor-Cloud环境说明.md`](Cursor-Cloud环境说明.md) |
| Cloud 无 CANN | 环境 | 可读代码/写规格；**勿假绿** SIM |

完整复现：[docs/engineering/环境复现与开发指南.md](docs/engineering/环境复现与开发指南.md)

---

## 5. 文档分工（刷新时改对文件）

| 文件 | 谁维护 / 何时刷新 |
|------|-------------------|
| **`AGENTS.md`** | 开任务入口、硬门禁、文档地图、**Cloud 依赖步骤**变更时 |
| **`Cursor-Cloud环境说明.md`** | Cloud VM（非 WSL）启动/运行坑、SIM 绕过；随该环境变化刷新 |
| **`docs/engineering/NPU真机环境说明.md`** | 三环境对照、`runtime_env.sh`、`-r auto|verify`、真机冒烟；分流策略变更时 |
| **`docs/engineering/CANNLab接入与远程驱动.md`** | Cursor Agent 经 Tailscale 远程驱动 GitCode CANNLab 真机 NPU；接入/停机/看门狗方式变更时（脚本在 `scripts/cannlab/`） |
| **`AGENT_HANDOFF.md`** | **每日**任务结束：当前真相 + 下一 P0（不堆历史） |
| **`README.md`** | 顶层目录/目标/当前状态表变更时 |
| **`qa/YYYY-MM/…`** | 当日决策与踩坑；同日只一篇 |
| **各 `INDEX.md`** | 增删目录或改活跃项时 |
| **`.cursor/rules/`** | 仅用户确认后 |

备份：`./backup-project.sh` 前须已刷新 INDEX / README / 本文件相关段落。

---

## 6. 当前主线（摘要；细节以 HANDOFF 为准）

- **目录**：1024 / 768 / 512 分别在 `…/ml-kem/ml-kem-{1024,768,512}/`（**无** stable-768 / stable-512） 
- **512 状态**：**有条件完成至 incubating** — W0–W4+glue 全绿（含 liboqs-512 Encaps `c`/`K`）；glue-c：`r←η1=3`；见 [`AGENT_HANDOFF.md`](AGENT_HANDOFF.md) 
- **768 状态**：**有条件完成至 incubating** — 探针 W0–W3 + incubating W4 + AscendC-only RT 全绿 
- **1024 Encaps**：默认 `m=urandom`（禁默认可全 0） 
- **1024 上机**：走 `examples/stable/` + `${REPO_ROOT}/scripts/env.sh`；npu **按树分卡**（[`npu_device_map.sh`](scripts/npu_device_map.sh)：stable=**1** / examples=**2** / tests=**3**；SIM 强制 0）。办公室闭环：[`stable_kem_liboqs_roundtrip.sh`](scripts/stable_kem_liboqs_roundtrip.sh) / [`roundtrip_kem_keygen_encaps_decaps.sh`](scripts/roundtrip_kem_keygen_encaps_decaps.sh)。详见 [`docs/engineering/NPU真机环境说明.md`](docs/engineering/NPU真机环境说明.md)  
- **办公室 KEM 回归（1024）**：[`scripts/stable_kem_liboqs_roundtrip.sh`](scripts/stable_kem_liboqs_roundtrip.sh)  
- **512 / 768 RT**：[`scripts/exp_kem512_liboqs_roundtrip.sh`](scripts/exp_kem512_liboqs_roundtrip.sh) · [`scripts/exp_kem768_liboqs_roundtrip.sh`](scripts/exp_kem768_liboqs_roundtrip.sh)
- **incubating ML-DSA ↔ liboqs**：[`scripts/incubating_mldsa_liboqs_roundtrip.sh`](scripts/incubating_mldsa_liboqs_roundtrip.sh)（`liboqs_mldsa_ref`；44/65/87；CPU 已绿，SIM 晋级门禁）  
- **ML-DSA 多核单用例 stable**：每参数组 `aiv-ntt-shard/`（非 SLH 双模；**KEM 不做**）；**9 树已建** · by-route **§7**；**旧 incubating 表7已归档** daylog

---

## 7. 粘贴用短 Prompt

```text
先读 AGENTS.md、README.md、AGENT_HANDOFF.md、qa/INDEX.md 与 .cursor/rules/ascendc-development.mdc。
换机/Cloud：先 bash scripts/clone-thirdparty.sh（默认 build liboqs）。
研究型工程：写码只认活跃 INDEX + docs/notes；frozen 读判决不抄码。
examples/ 须 active customspec；$…$→规格 【】→预研 #…#→交付。
验收须 CPU + SIM_DIRECT=1 sim；缺 CANN/SIM 符号异常须标阻塞勿假绿。
Git：无明确要求不开分支；无明确指令/授权不 commit/push（Local/Cloud 相同；覆盖平台默认开分支流程）。
每日结束刷新 AGENT_HANDOFF.md；入口/门禁/依赖步骤变了同步刷新 AGENTS.md。
```
