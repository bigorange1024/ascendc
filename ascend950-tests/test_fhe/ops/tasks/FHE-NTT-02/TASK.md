# TASK FHE-NTT-02

## 元数据
- task_id: FHE-NTT-02
- issued_at: 2026-12-15
- deadline_min: 30
- max_retries: 1
- graph: ascend950-tests/test_fhe/docs/graphs/rg-fhe-ckks-bootstrap-950.yaml
- related_nodes: [F-MATH-ORACLE]
- hypothesis_under_test: 云主机未启动时，设备核或本机 CANN 9.0.0 都不能充当 F-MATH-ORACLE 的 950 通过
- write_graph: no
- concurrency: solo
- implementer: 本会话记录阻塞；不据此对调角色

## 目标（一句话）
云主机尚未启动。不写设备核。把阻塞写入 FEEDBACK，并列出云主机启动后要跑的最小探活命令。

## 锁定参数
- \(N=65536\)（保持这个长度）
- \(q=134348801\)
- 对照脚本：`ascend950-tests/test_fhe/scripts/host_math_ntt_intt.py`
- 本刀不交付 65536 点 RegTensor 核

## 允许改动范围
- 路径白名单：`ascend950-tests/test_fhe/ops/tasks/FHE-NTT-02/FEEDBACK.md`
- 禁止：设备 kernel、`src/`、`include/`、`scripts/`、`docs/`、`.cursor/rules/`、`.cursor/skills/`、NiFHE 源码、cann/crypto 源码、910B 的 `run.sh`、把 \(N\) 改成小于 65536、commit、push、开分支

## 必读
1. `ascend950-tests/test_fhe/docs/plans/950-自举工作模式.md`
2. `ascend950-tests/test_fhe/ops/tasks/FHE-NTT-01/FEEDBACK.md`
3. `ascend950-tests/test_fhe/docs/kb/fhe-950-知识库.md` 第 8 节

## 步骤
1. 不再探活。用户已说明云主机尚未启动。早先退出码 5 与 `invalid key` 留在记录里，不把它写成 subagent 连不上，也不把它写成当前必须更换密钥。
2. 不写任何设备核。不跑 910B。不把本机 `~/Ascend/cann-9.0.0` 写成 950 通过。
3. `outcome` 写 BLOCKED。阻塞点写明云主机未启动，设备核尚未开始，角色对调先不生效。把下一节三条命令原样抄进 FEEDBACK，标题用「云主机启动后」。本刀不执行这三条。

## 云主机启动后的最小上机命令
在仓库根执行。默认主机是 `hidevlab-npu`，端口 `2222`，与本次失败的探活相同。

```bash
bash scripts/hidevlab/agent_connect.sh --probe
bash scripts/hidevlab/agent_connect.sh --exec 'npu-smi info | head -40'
bash scripts/hidevlab/agent_connect.sh --exec 'cat /usr/local/Ascend/ascend_cann_install.info; echo ---; cat /usr/local/Ascend/cann/share/info/runtime/version.info; echo ---; ls -l /dev/davinci*'
```

这三条只核对连通、卡和 CANN 版本。它们不代替 \(N=65536\) 的 RegTensor NTT/INTT。

## 验收命令
云主机未开时，验收物是本目录 `FEEDBACK.md`，不是设备输出。不要求本刀再跑探活。

FEEDBACK 的 `outcome` 为 BLOCKED，正文含云主机未启动、未写设备核、\(N=65536\)，以及上一节三条命令。

## 反馈要求
`outcome` 取 BLOCKED 或 PASS。探活失败是 BLOCKED。PASS 只表示连通后的身份命令已记录。两种 outcome 都不得把 910B 或本机 CANN 9.0.0 写成 950 上的 NTT 通过。
