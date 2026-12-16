# FEEDBACK FHE-NTT-02

## 结果摘要
- outcome: PASS
- one_liner: 950PR 上 N=65536 负循环 NTT/INTT 四条向量与 host_math_ntt_intt.py 逐项相同，正变换在 [0,q)。

## 2026-12-16 设备端点

新 Cloud Secret 探活 `CONNECT_OK`。卡是 Ascend950PR，逻辑设备 0，`npu-smi 25.7.rc1.10`，CANN 9.1.0（`/usr/local/Ascend/cann-9.1.0`；`ascend_cann_install.info` 不存在，版本在 `cann/share/info/runtime/version.info`）。`/dev/davinci4`。

`ascend950-tests/test_fhe` 在 HiDevLab `/workspace/ascendc` 上：

```text
KERNEL_COMPUTE_BUDGET_SEC=420 bash run.sh
[wall_sec] 7.215
[PASS] all_zero / one_half / one_q_minus_one / random
[SUCCESS] fhe negacyclic ntt/intt 端点与 Host 相同
```

跑完 `npu-smi`：Health OK，NPU Util 0%，No running processes。

列蝶形在向量寄存器里做。和与原来的 u 不能共用寄存器，否则差支路变成原来的 u。64 点行 DIT 改标量：同一套 Gather/Scatter 在随机向量上有整行错误，标量 Shoup 与 Host 一致。N 与 q 没有改。

## 对图谱的影响
| node_id | effect | evidence_path |
|---------|--------|---------------|
| F-MATH-ORACLE | 设备端点已对齐 Host | `ascend950-tests/test_fhe/src/fhe_negacyclic_ntt.cpp` |

## 早先阻塞（保留）
- 更换密钥之前：云主机未入网，设备核未写。下面两节是当时的记录。

## 当时的图谱记录
| node_id | effect | evidence_path |
|---------|--------|---------------|
| F-MATH-ORACLE | n/a | 更换密钥之前，设备核尚未开始。 |

## 当时的实际改动
- 只改了本文件和任务书。设备核是更换密钥之后才写的。

## 命令与关键日志
本刀没有再跑探活。用户已说明云主机尚未启动。

早先一次探活（云主机未开时的记录，不作为连通能力结论）：

```text
bash scripts/hidevlab/agent_connect.sh --probe
EXIT:5
invalid key: API key does not exist
hidevlab-npu:2222 不可达
```

\(N=65536\) 未改小。未跑 910B。本机 CANN 9.0.0 不是 950 通过。

## 2026-12-16 人侧已 READY、Agent 未入网

人侧贴回：`ts_ip=100.107.12.124`，`ts_hostname=hidevlab-npu`，`sshd=127.0.0.1:2222`，`ssh_user=root`，`boot_time=2026-12-16T11:05:22+00:00`。

本会话只探活一次，约 45s 后停止，没有重试，没有同步代码，没有跑 `npu-smi`：

```text
bash scripts/hidevlab/agent_connect.sh --probe
backend error: invalid key: API key does not exist
PROBE_RC=124
```

Cloud Secret `TAILSCALE_AUTHKEY` 仍被控制面拒绝。WebIDE 节点在线不能代替本 Agent 入网。设备核仍未写。\(N=65536\) 未改。

## 云主机启动后
在仓库根执行。这三条只核对连通、卡和 CANN 版本，不代替 \(N=65536\) 的 RegTensor NTT/INTT。

```bash
bash scripts/hidevlab/agent_connect.sh --probe
bash scripts/hidevlab/agent_connect.sh --exec 'npu-smi info | head -40'
bash scripts/hidevlab/agent_connect.sh --exec 'cat /usr/local/Ascend/ascend_cann_install.info; echo ---; cat /usr/local/Ascend/cann/share/info/runtime/version.info; echo ---; ls -l /dev/davinci*'
```

## 意外发现
- 无。

## 建议下一刀
云主机启动后先跑上面第一条。能连上则由编码侧写 RegTensor NTT/INTT，端点对照 `scripts/host_math_ntt_intt.py`。仍连不上再对调，由本会话上机。
