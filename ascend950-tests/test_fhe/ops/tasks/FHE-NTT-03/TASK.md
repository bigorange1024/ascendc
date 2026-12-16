# TASK FHE-NTT-03

## 元数据
- task_id: FHE-NTT-03
- issued_at: 2026-12-16
- deadline_min: 40
- max_retries: 1
- graph: ascend950-tests/test_fhe/docs/graphs/rg-fhe-paper-repro-950.yaml
- related_nodes: [Q-LAZY-VS-BIT, D-HOLD-LAZY, D-EXP-ORDER]
- hypothesis_under_test: 列蝶形组内 Shoup 差与和可以先不落在 [0,q)，只要写 UB 前折回，正变换与 INTT 端点仍等于 host_math_ntt_intt.py
- write_graph: no
- concurrency: solo
- implementer: 编码侧。主控不改核。

## 目标（一句话）
阶段 2：64 lane 列蝶形内部保留非规范剩余，只在 `StoreAlign` 前折回 \([0,q)\)。四条向量的正变换与 INTT 仍与 Host 逐项相同。

## 锁定参数
- \(N=65536\)，\(q=134348801\)，不改
- 对照：`scripts/host_math_ntt_intt.py` 生成的四条向量（全 0、下标 0 为 \(\lfloor q/2\rfloor\)、下标 1 为 \(q-1\)、种子 20261215）
- 单 AIV，`ASCEND_DEVICE_ID=0`
- 行 DIT、点乘、扭转、转置、表布局、逆变换缩放都不改
- 下一阶段才把下一级根乘进广播常数。本刀不做

## 允许改动范围
- 路径白名单：
  - `ascend950-tests/test_fhe/src/fhe_negacyclic_ntt.cpp`
  - `ascend950-tests/test_fhe/ops/tasks/FHE-NTT-03/FEEDBACK.md`
- 禁止：改 \(N\) 或 \(q\)、改表、改 Host 对照、改行 DIT、从 NiFHE 或 cann/crypto 抄核、改 `.cursor/`、commit、push、开分支、手改 yaml

## 必读
1. `ascend950-tests/test_fhe/docs/plans/950-自举实验计划.md` 阶段 2
2. `ascend950-tests/test_fhe/src/fhe_negacyclic_ntt.cpp` 里现有 `ShoupMulReg`、`AddSubModReg`、`ColButterflyVF`
3. `ascend950-tests/test_fhe/ops/tasks/FHE-NTT-02/FEEDBACK.md`

## 必须实现的列蝶形
输入 \(u,v,w\) 仍在 \([0,q)\)。现有注释已证明：Shoup 的低 32 位差 \(r\) 落在 \([0,137445095]\)，且 \(137445095<2q\)。本刀不要对 \(r\) 做最后那次「大于 \(q-1\) 就减 \(q\)」。

记 \(2q=268697602\)。在同一个 VF 里、写出之前：

1. \(r\) 保持上述未折叠的差。
2. 和 \(s=u+r\)。上界 \(271793895<2^{32}\)，且 \(s<3q\)。
3. 差用正代表，避免无符号回绕：\(t=u+(2q-r)\)。\(t<2^{32}\) 且 \(q<t<3q\)。
4. \(s\) 与 \(t\) 各做最多两次向量折叠：若大于 \(q-1\) 则减 \(q\)，再判一次。用已有的 `Compares` / `Select` / `Sub`，VF 内不要写运行期标量 `if`。
5. `StoreAlign` 只写折叠后的 \(s,t\)。二者必须在 \([0,q)\)。
6. 折叠后的值仍写回 GM，供下一级 Shoup 使用。下一级的 \(a\) 必须仍在 \([0,q)\)，否则现有 Shoup 证明不成立。不要把未折叠的 \(r,s,t\) 写出 GM。

和与原来的 \(u\) 不能共用寄存器。这一条阶段 1 已经踩过。

## 步骤
1. 只改列蝶形 VF。复用本文件已有的 `Add`、`Sub`、`Mull`、`Compares`、`Select`、`Duplicate`、`LoadAlign`、`StoreAlign`。不新调其它 AscendC API 时不必改查阅索引。
2. 函数头和折叠处用中文写明：未折叠区间、上界、为何最多减两次 \(q\)、为何差走 \(u+(2q-r)\)。
3. 本机已 `CONNECT_OK`。在仓库根同步后上机，不要再做多轮探活：
   ```bash
   bash scripts/hidevlab/sync_paths.sh ascend950-tests/test_fhe
   bash scripts/hidevlab/agent_connect.sh --exec 'cd /workspace/ascendc/ascend950-tests/test_fhe && bash run.sh'
   bash scripts/hidevlab/agent_connect.sh --exec 'npu-smi info | head -40'
   ```
4. 默认 `bash run.sh`。不要改 \(N\)、不要关核、不要换 910。计算段超时（退出码 124）当成挂死：记进 FEEDBACK 后停止，不要加预算空转。
5. 端点不一致时只允许复查折叠次数和寄存器别名，重跑一次。仍不一致则 `outcome: FAIL`，不要改对照，不要改参数。

## 验收命令
远端 `bash run.sh` 四条向量都是 `[PASS]`，日志有 `[SUCCESS] fhe negacyclic ntt/intt 端点与 Host 相同`。跑完 `npu-smi` 利用率回到 0，无残留进程。

## 反馈要求
`FEEDBACK.md` 的 `outcome` 取 PASS、FAIL 或 BLOCKED。PASS 要写墙钟、四条向量、以及「未折叠的是 \(r\) 与写出前的 \(s,t\)，GM 上仍是 \([0,q)\)」。连不上或超时是 BLOCKED，停，不要循环重试探活。
