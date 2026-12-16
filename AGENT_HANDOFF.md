# AGENT_HANDOFF

**日期**：2026-12-16  
**分支 / tip**：`main`（本交接与 FHE 计划、任务书、Host 对照一并推送）  
**当日刀**：HiDevLab 已在线，旧 Cloud Agent 未入网。代码未同步，设备核未写。请新 Agent 接班上机。

## ★ 接班（先做这个）

人侧 WebIDE 已 READY，时间 2026-12-16 19:05（新加坡）：`hidevlab-npu`，Tailscale `100.107.12.124`，SSH `127.0.0.1:2222`，用户 `root`，模式 `userspace+serve`。旧 Agent 在 19:07 和 19:28（新加坡）各探活一次，Cloud Secret `TAILSCALE_AUTHKEY` 都被控制面拒绝：`invalid key: API key does not exist`。正在运行的 Agent 和同一台虚拟机上的子代理都不会重新读取 Secret。用户已更换密钥，并另起新 Cloud Agent 接班。新 Agent 启动时会拿到当前 Secret。不要把密钥贴进聊天，也不要打印 `TAILSCALE_AUTHKEY`。

旧 Agent 没有把代码同步到远端 `/workspace/ascendc`，没有跑 `npu-smi`，没有写设备核。NPU 上没有本任务拉起的计算。若新 Agent 一小段时间仍连不上，停下来汇报，不要反复重试，也不要让 950 空转。

连上之后按这个顺序做：

1. `bash scripts/hidevlab/agent_connect.sh --probe`，看到 `CONNECT_OK` 再继续。
2. 用 `scripts/hidevlab/sync_paths.sh` 把 `ascend950-tests/test_fhe` 以及上机所需脚本同步到远端 `/workspace/ascendc`。远端还没有这份实验树。
3. 跑 FHE-NTT-02 里留下的三条核对：探活、`npu-smi info`、CANN 安装信息与 `/dev/davinci*`。这三条只证明连通、卡和版本。
4. 核对通过后才写 \(N=65536\) 的 RegTensor NTT/INTT。端点对照 `ascend950-tests/test_fhe/scripts/host_math_ntt_intt.py`，\(q=134348801\)。正变换端点必须落在 \([0,q)\)。FHE-NTT-01 的 Host 对照已经通过。FHE-NTT-02 只记录了阻塞，不是 950 通过。

本机 CANN 9.0.0 和 910B 都不是 950 通过。NiFHE 与 `crypto-master` 只供阅读。

## ★ 下一刀

FHE-NTT-01 已通过：`scripts/host_math_ntt_intt.py`，\(q=134348801\)，四条向量往返一致，正变换端点在 \([0,q)\)。`F-MATH-ORACLE` 在自举图。设备核尚未开始。

| 先读 | 路径 |
|------|------|
| 本刀任务书 | `ascend950-tests/test_fhe/ops/tasks/FHE-NTT-02/TASK.md` |
| 工作模式 | `ascend950-tests/test_fhe/docs/plans/950-自举工作模式.md` |
| 知识库 | `ascend950-tests/test_fhe/docs/kb/fhe-950-知识库.md` §8 |
| 推理图 | `rg-fhe-ckks-bootstrap-950.yaml` 的 `F-MATH-ORACLE`（39 节点）；复现图 `F-THREE-NUMS` 只指向它（23 节点） |
| 对照程序 | `ascend950-tests/test_fhe/scripts/host_math_ntt_intt.py` |
| 只供阅读 | `thirdparty/NiFHE-main/`、`thirdparty/crypto-master/` 的 NTT。二者都不是通过线 |

开放问题仍是 `Q-EXPORT-QP`、`Q-EXPORT-EVALMOD`、`Q-950-LATENCY`。论文没有公开源码。

## ★ 拍板

- 实验直接上 **950PR**。910B3 不作为本计划路径。
- **RegTensor 必用**。
- **NiFHE 只供阅读，不作为评价标准。** 通过线是数学 NTT 的端点规范剩余；自举用论文的最大绝对误差比特数。
- 效果参照论文 910B4：自举 0.95 s / 10.24 bit，NTT 尾波 1.52 ms → 1.13 ms。这些不是 950 的验收线。

## ★ 不做

不把 PQC 的 `rg-*-950.yaml` 当自举图。不改 `.cursor/skills/`。不走 `examples/` 晋级。未获指令不提交、不推送。
