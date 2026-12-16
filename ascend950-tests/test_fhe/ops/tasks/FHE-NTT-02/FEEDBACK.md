# FEEDBACK FHE-NTT-02

## 结果摘要
- outcome: BLOCKED
- one_liner: 云主机尚未启动，设备核未写。早先探活不能用来判断 subagent 能否连上。

## 对图谱的影响
| node_id | effect | evidence_path |
|---------|--------|---------------|
| F-MATH-ORACLE | n/a | 本刀不改变 Host 对照结论。设备核尚未开始。 |

## 实际改动
- 本文件。
- 任务书改成与「云主机未启动、对调先不生效」一致。
- 未写设备核，未改 `src/`、`include/`、`scripts/`。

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
