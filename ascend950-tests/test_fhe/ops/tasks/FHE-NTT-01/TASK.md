# TASK FHE-NTT-01

## 元数据
- task_id: FHE-NTT-01
- issued_at: 2026-12-15
- deadline_min: 90
- max_retries: 1
- graph: ascend950-tests/test_fhe/docs/graphs/rg-fhe-paper-repro-950.yaml
- related_nodes: [F-MATH-ORACLE]
- hypothesis_under_test: 自行列出的 28 bit 素数上，环 \(R_q=\mathbb{Z}_q[X]/(X^N+1)\) 的 Host 数学 NTT/INTT 能作为阶段 1 的对照程序
- write_graph: no
- concurrency: solo

## 目标（一句话）
在本子项目里放下 \(N=65536\)、\(q=134348801\) 的 Host 数学 NTT/INTT，并证明 INTT 回到原系数、端点在 \([0,q)\)。本刀不写设备核。

## 锁定参数
- \(N=65536\)
- \(q=134348801\)（\(2^{27}<q<2^{28}\)，\(q\equiv 1\pmod{131072}\)）
- 系数代表：\([0,q)\)
- 正变换：在 \(2N\) 次本原单位根的奇数幂上求值
- 逆变换：回到原系数；\(N^{-1}\) 乘在逆变换写出时

## 允许改动范围
- 路径白名单：`ascend950-tests/test_fhe/scripts/`、`ascend950-tests/test_fhe/ops/tasks/FHE-NTT-01/FEEDBACK.md`
- 禁止：设备 kernel、`docs/graphs/`、`docs/kb/`、`.cursor/rules/`、`.cursor/skills/`、NiFHE 源码、cann/crypto 源码、910B 的 `run.sh`、commit、push

## 必读
1. `ascend950-tests/test_fhe/docs/plans/950-自举实验计划.md` 的评价标准与阶段 1
2. `ascend950-tests/test_fhe/docs/plans/950-自举工作模式.md`

## 步骤
1. 写 Host 对照程序。自研代码用详细中文注释：文件头、函数头、循环在算什么。
2. 用三个系数向量做往返：全 0、一个位置为 \(\lfloor q/2\rfloor\)、一个位置为 \(q-1\)。再加一条随机系数向量。
3. 检查正变换输出落在 \([0,q)\)，逆变换与输入逐系数相同。
4. 探测本机有没有 950 / CANN 9.1。只记录命令与退出信息。没有也不改走 910B。
5. 把结果写入本目录 `FEEDBACK.md`。未完成也要交，写明阻塞点。

## 验收命令
在 `ascend950-tests/test_fhe` 下运行对照程序自身的入口。退出码 0，且日志里能看到四条向量的往返都相同。

## 反馈要求
`outcome` 取 PASS、FAIL 或 BLOCKED。对照程序失败是 FAIL。对照程序通过、只是本机没有 950，仍是 PASS，并在反馈里写明设备核尚未开始。
