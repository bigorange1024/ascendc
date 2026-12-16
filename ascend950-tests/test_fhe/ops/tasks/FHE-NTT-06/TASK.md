# TASK FHE-NTT-06

## 元数据
- task_id: FHE-NTT-06
- issued_at: 2026-12-16
- deadline_min: 50
- max_retries: 1
- graph: ascend950-tests/test_fhe/docs/graphs/rg-fhe-paper-repro-950.yaml
- related_nodes: [D-EXP-ORDER, F-LAZY-ROW]
- hypothesis_under_test: 同一套蝶形换 2 个、再换 4 个 28 bit 素数，端点仍等于各自的数学 NTT
- write_graph: no
- concurrency: solo
- implementer: 编码侧。主控不改核。

## 目标（一句话）
阶段 5：蝶形配对、懒折叠和列融合都不变，只把模数从 1 个加到 2 个，通过后再加到 4 个。每个素数单独对照。

## 锁定参数
- \(N=65536\) 不变
- 先跑这两条，两条都过才跑四条：
  - 134348801（原来的）
  - 135135233
- 四条是上面两条再加 136314881、138412033
- 每条都满足 \(2^{27}<q<2^{28}\)、素数、\(2N\mid(q-1)\)
- 四条向量的形状不变：全 0、下标 0 为 \(\lfloor q/2\rfloor\)、下标 1 为 \(q-1\)、种子 20261215 的系数落在 \([0,q)\)
- 不改列的 stage 0/1 融合条件，不改行的六级折叠次数，不引入 Gather
- 不做自举，不列 L=46 的素数表

## 界（不要为此改折叠次数）
对这个区间里的素数，Shoup 低 32 位差满足 \(r<q+q^{2}/2^{32}<q+2^{24}<2q\)。
所以 \(s=u+r<3q\)，\(t=u+(2q-r)\) 不借位且小于 \(3q\)。两次减 \(q\) 仍然够。点乘那条只减一次也仍然够。不要加第三次，也不要换约简公式。

## 允许改动范围
- `src/fhe_negacyclic_ntt.cpp`：只把写死的 `kFheQ` 换成核参数 `q`。`Duplicate` 这个标量。和 `kFheQm1` 的立即数比较改成与寄存器里的 `q-1` 比较。`Compare` 本文件已经在用。
- `src/main.cpp`：launch 多传一个 `uint32_t q`
- `include/fhe_ntt_tables.hpp`：`kFheQ` 可以留作第一条素数的常数，算术不要再读它
- `scripts/host_math_ntt_intt.py`、`scripts/gen_fhe_ntt_io.py`、`scripts/verify_fhe_ntt.py`、`run.sh`
- `ops/tasks/FHE-NTT-06/FEEDBACK.md`
- 禁止：改 \(N\)、改蝶形配对、改折叠次数、从 NiFHE 抄核、commit、push、开分支

## 步骤
1. 核参数 `q` 从 Host 传入。表仍由现有生成函数按这个 `q` 填，布局偏移不变。
2. `host_math_ntt_intt.py` 的 `Q` 读环境变量 `FHE_Q`，缺省仍是 134348801。单位根还是从底数 2 往上找第一个。不要另写一套 NTT。
3. 先只跑两条。在仓库根：
   ```bash
   bash scripts/hidevlab/sync_paths.sh ascend950-tests/test_fhe
   bash scripts/hidevlab/agent_connect.sh --exec 'cd /workspace/ascendc/ascend950-tests/test_fhe && FHE_PRIMES="134348801 135135233" bash run.sh'
   ```
4. 两条里每个素数的四条向量都 `[PASS]` 之后，再跑四条：
   ```bash
   bash scripts/hidevlab/agent_connect.sh --exec 'cd /workspace/ascendc/ascend950-tests/test_fhe && FHE_PRIMES="134348801 135135233 136314881 138412033" bash run.sh'
   ```
5. 任一条端点失败就停，不要加下一个素数，也不要改蝶形。退出码 124 写成 BLOCKED 后停止。跑完看 `npu-smi`，利用率应回到 0。

## 验收
两素数那一轮和四素数那一轮都有 `[SUCCESS]`。134348801 的四条向量不能退步。每个素数的正变换在自己的 \([0,q)\)，逆变换回到该素数下的原系数。

## 反馈要求
`outcome` 取 PASS、FAIL 或 BLOCKED。PASS 要分开写两素数墙钟和四素数墙钟。FAIL 写明是哪一个素数、哪一条向量。
