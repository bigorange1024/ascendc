# AGENT_HANDOFF

**日期**：2026-12-17  
**读者**：新来的 Cloud Agent。先读完本文件，再动手。细节在文末路径里，不要从 PQC 笔记另起一套目标。  
**分支 / tip**：`main` @ `68b61bbe` 之后的本提交。  
**此刻停在哪**：单条多项式的 NTT+INTT 已在 950PR 上对齐 Host。热态一次 launch（正变换加逆变换）约 350 µs。约 7 s 的进程墙钟是 aclInit 和 aclFinalize。下一阶段是 5B：先把正变换单独计时（FHE-NTT-11），再用已有的四个素数做同一次 launch（FHE-NTT-12）。自举参数仍缺，自举核未写。

## 1. 最终要达成什么

在一块 **Ascend 950PR** 上复现论文 NPUFHE（arXiv:2611.29353，本地 PDF `library/documents/NPUFHE-Ascend-CKKS-2026.pdf`）的 **CKKS-RNS 全槽自举**。希望性能比 910B4 更好，保底也要在精度和时延上接近论文。950 的向量核规模和 RegTensor 驻留是用来争取更优性能的架构条件。

做完时设备上应有这几样：

- 全槽：\(N=65536\)，复数槽 \(N/2=32768\)。
- 真实评估密钥，双素数 rescale。
- 精度口径是全部输出槽上、解密值与参考明文的最大绝对误差，取 \(-\log_2\)。论文在 910B4 上是 **10.24 bit**。CPU 单线程对照是 10.60 bit / 294.83 s。保底接近 10.24 bit。
- 性能希望更好：整段自举热态快于 910B4 的 **0.95 s**，NTT 尾波快于 **1.13 ms**（论文在 40 个 Vector、\(g=16\) 上从 1.52 ms 降到 1.13 ms）。保底是这两项都接近论文。工人数用这块 950PR 的实际 AIV 数，不照搬 40。单条多项式的 NTT+INTT 热态 launch 已经约 350 µs。约 7 s 是 host 进程启停，不要再把它当成核的时延。
- 论文三件优化在 950 上的对应做法：
  - **BO-NTT**：蝶形留在寄存器，模恢复只放在写出边界；下一级根能并进广播常数的就并进去。
  - **Compact Shoup**：评估密钥每系数只存 4 字节商，使用时在寄存器里恢复并乘加。
  - **CAPT**：按这块 950PR 的实际 AIV 数重切尾波。论文的 40 个 Vector、\(g=16\)、1.52 ms → 1.13 ms 只说明切法，不沿用那组工人数。

NTT 的通过线是环 \(R_q=\mathbb{Z}_q[X]/(X^N+1)\)：

- 写出的系数在 \([0,q)\)。
- 该向量等于对 \(2N\) 次本原单位根奇数幂的求值。
- INTT 回到原系数。\(N^{-1}\) 乘在写出时。
- 段内中间值可以不是规范剩余。端点必须是。

自举的保底是精度接近 10.24 bit，热态时延接近 0.95 s，NTT 尾波接近 1.13 ms。希望在保底之上把时延做得更短。单条多项式的 NTT 时延已经量过，记在 `F-SYNC-US`。自举整段的 0.95 s 要等 Q/P 和 EvalMod 列出之后再测。

方案是 CKKS-RNS。评价材料是数学定义和论文口径。NiFHE、cann/crypto、PQC 的 NTT 都只供阅读。

## 2. 已经做成的，以及下一刀

阶段 1–5 是单条到四条 28 bit 素数上的负循环 NTT/INTT。对照程序是 `ascend950-tests/test_fhe/scripts/host_math_ntt_intt.py`。四条向量：`all_zero`、`one_half`、`one_q_minus_one`、`random`（种子 20261215）。实现在 `ascend950-tests/test_fhe/src/fhe_negacyclic_ntt.cpp`。单 AIV，`ASCEND_DEVICE_ID=0`。缺省 `bash run.sh` 只跑 \(q=134348801\)。

| 阶段 | 任务 | 墙钟 | 结果 |
|------|------|------|------|
| 1 端点 | FHE-NTT-02 | 7.215s | 与 Host 相同 |
| 2 列懒约减 | FHE-NTT-03 | 8.002s | `Q-LAZY-VS-BIT` 关闭 |
| 3 列根并进广播 | FHE-NTT-04 | 8.041s | `start%4==2` 的差乘 stage 1 第 1 号根，length=4 用 \(w=1\) |
| 4 行写出规则 | FHE-NTT-05 | 8.205s | 六级标量。Gather/Scatter 在随机向量上整行出错，这一级保持标量 |
| 5 两素数 | FHE-NTT-06 | 14.646s | 134348801、135135233 |
| 5 四素数 | FHE-NTT-06 | 29.027s | 再加 136314881、138412033 |

上表的秒数是 host 进程墙钟，含 aclInit 和 aclFinalize，不是核的计算。FHE-NTT-10 把 launch 到 SynchronizeStream 拆出来之后，热态一次 NTT+INTT 约 350 µs。\(N\) 没有改小。跑完 `npu-smi`：Ascend950PR，Health OK，Util 0%，无残留进程。

素数都满足 \(2^{27}<q<2^{28}\) 且 \(2N\mid(q-1)\)。\(r<q+2^{24}<2q\) 在这个区间成立，所以写出前最多减两次 \(q\)。

**FHE-NTT-07 已做完文献核对，结果是 BLOCKED。** 论文评估节写 \(N=65536\)、\(L=46\)、\(\beta=3\)、\(K=16\)，出口保留 22 个 Q 基 limb；动机节和消融节写 \(L=40\)、\(K=14\)、\(\beta=3\)。两套都没有 \(q/p\) 整数值、scale 和各阶段塔数。自举 EvalMod 的系数、次数、倍角次数和旋转索引也没有。ResNet-20 的 59 次 Chebyshev 是网络激活，不能填进来。事实在图节点 `F-PAPER-COUNTS` 和知识库 §9。参数没列出来之前，不写 Compact Shoup、rescale、线性变换、EvalMod 或完整自举，也不要猜 Chebyshev 次数。这张表不从 GPU 导出。FHE-NTT-08 按这块卡的 28 个 AIV 切分，端点仍等于 Host。FHE-NTT-09 把 length≤512 的列组留在 UB，四素数进程墙钟 30.410 s。FHE-NTT-10 把行改成整掩码 Gather，不调用 Scatter，端点仍等于 Host。热态 sync：847.5、357.5、350.0、349.1 µs。setup 1.736 s，teardown 4.360 s，进程墙钟 7.011 s。不再为这 7 秒改核。自举仍停在缺表。

阶段 6 的顺序（实验计划）：

1. 列出论文链的 Q/P：\(2^{27}<q<2^{28}\)、\(2N\mid(q-1)\)、\(L=46\)、\(K=16\)、\(\beta=3\)，以及各阶段塔数。来源写进 `Q-EXPORT-QP`。论文没给出的表，就停在这一问，把缺的列名写进知识库，请用户定来源。
2. 列出 EvalMod 的 Chebyshev 次数、倍角次数、pre/post/correction 与旋转索引。来源写进 `Q-EXPORT-EVALMOD`。未导出就停。
3. Compact Shoup：恢复出的系数与原系数相同，每系数 4 字节。
4. 双素数 rescale 与密钥切换，输出是规范剩余。
5. 线性变换用对角密文乘，再接 EvalMod。次数用上一步列出的值。
6. 完整自举，报告全部输出槽的 \(-\log_2\varepsilon_{\max}\)。
7. 按这块卡的 AIV 数重测尾波切分。通过线是跨波边界的时延跳变变窄。

HiDevLab 已经能连：`hidevlab-npu`，`100.107.12.124`，SSH `2222`，用户 `root`。CANN 9.1.0 在远端 `/usr/local/Ascend/cann-9.1.0`。版本看 `cann/share/info/runtime/version.info`。探活用 `bash scripts/hidevlab/agent_connect.sh --probe`，看到 `CONNECT_OK` 再同步。同步用 `scripts/hidevlab/sync_paths.sh`，远端根 `/workspace/ascendc`。密钥是 Cloud Secret `TAILSCALE_AUTHKEY`，不要打印。一小段时间连不上就停下来汇报，不要让 950 空转。本机 CANN 9.0.0 和 910B 都不是 950 通过。

## 3. 实验方式与工具

代码只放在 `ascend950-tests/test_fhe/`。这是独立子项目，不走 `examples/` 的 incubating → stable。

| 用途 | 工具 |
|------|------|
| 上机 | `bash scripts/hidevlab/agent_connect.sh --probe`，然后 `sync_paths.sh`，在远端 `ascend950-tests/test_fhe` 里 `bash run.sh` |
| 数学对照 | `scripts/host_math_ntt_intt.py`。设备输出用 `scripts/verify_fhe_ntt.py` 对拍。多素数用 `FHE_PRIMES`，单素数用 `FHE_Q` |
| 怎么写 RegTensor | `thirdparty/cannbot-skills/` 的 `ops/ascendc-regbase-best-practice`。这个目录不进 Git。不在就停，向用户要包，不要凭记忆写核 |
| API 对不对 | `thirdparty/cannbot-knowledge/` 的 `knowledge-query`，平台 ID 用 **`950`**。同时查仓内 `library/documents/CANN-AscendC算子开发接口参考-查阅索引.md`，没有记录就查 CANN 9.0 PDF 并在同一轮写回索引 |
| 推理图校验 | `thirdparty/reasoning-graph-skill` 的 `rg_validate.py` |
| 只读参考 | `thirdparty/NiFHE-main/`、`thirdparty/crypto-master/`（dav-2201，单相核 \(N\le 256\)）、任务书 `library/documents/昇腾NPU-CKKS自举任务书-20261126.txt` |

写核时带着这些约束：一条 `RegTensor` 是 64 个 `uint32`；寄存器最多 32 个，寿命只在单个 VF 内；64 位中间积用 `RegTraitNumTwo` 拆高低 32 位；具名寄存器，不做动态下标；VF 内 `LoadAlign` / `StoreAlign`，`DataCopy` 在 VF 外；28 bit 乘积用 `Mull`。列方向已经是 RegTensor。64 点行 DIT 保持标量，直到有新的任务书专门改这一级。侧车是 CANN 9.1，不把 9.0 的作用域宏当成已经在 9.1 上验证过。

自研 C++ / Python 与实现同一轮写详细中文注释。已锁定的 \(N=65536\) 和上表里的素数、融合条件，没有用户同意不改。

上机验收以远端 `bash run.sh` 的退出码和与 Host 逐系数一致为准。失败时先看端点是否仍在 \([0,q)\)、单位根阶是否为 \(2N\)、\(N^{-1}\) 乘在哪一次写出。墙钟变长而端点仍对，记成性能事实，不改 \(N\) 换一条更容易的路径。

## 4. 怎么推理，怎么整理知识库

主控维护三处，编码侧不改这三处：

| 处 | 路径 | 记什么 |
|----|------|--------|
| 实验通过线 | `docs/plans/950-自举实验计划.md` | 阶段 1–6 的判定。执行以这份为准 |
| 论文怎么接到 950 | `docs/plans/950-自举阶段性计划.md` | BO-NTT / Compact Shoup / CAPT 的改写方式 |
| 知识库 | `docs/kb/fhe-950-知识库.md` | 已经核对过的参数、端点、墙钟、还开着的问题。§8 是阶段 1–5 的实测 |
| 自举实现图 | `docs/graphs/rg-fhe-ckks-bootstrap-950.yaml` | 从第一刀到完整自举的依赖。`F-MATH-ORACLE` 只在这张图 |
| 复现实验图 | `docs/graphs/rg-fhe-paper-repro-950.yaml` | 阶段 1–5 怎么做。`F-THREE-NUMS` 指向自举图，不另立同名节点 |

两张 yaml 都由生成器产出。改结论时改 `scripts/gen_bootstrap_rg.py` 或 `scripts/gen_repro_rg.py`，重跑生成器，再跑 `rg_validate.py`。不要手改 yaml。节点是 Q（未解问题）、F（已核对事实）、J（由事实推出的判断）、D（人拍板的决策）。开放问题不能当成后面节点的已验证前提。

每刀收尾按这个顺序写，缺一处就不算这刀归档完：

1. 编码侧把日志和 `outcome` 写入 `ops/tasks/<ID>/FEEDBACK.md`。
2. 主控用对照程序或 FEEDBACK 里的原始日志验收。端点不对就不把该节点标成 verified。
3. 新事实写进对应生成器，重跑，校验通过。
4. 可复用的参数和实测补进知识库相应节，并改 `docs/kb/INDEX.md` 里那一行说明（若范围变了）。
5. 当日纪要追加到已有的 `qa/2026-12/2026-12-16-950-NTT端点.md`；跨日则新建 `qa/2026-12/YYYY-MM-DD-<关键词>.md`，同一天只留一篇。同步 `qa/2026-12/INDEX.md` 与 `qa/INDEX.md`。
6. 把「停在哪、下一刀」写回本文件。

PQC 的 `docs/specs/reasoning-graphs/rg-*-950.yaml` 不进入这条链。

## 5. 谁写任务书，谁写核

沿用 `docs/plans/950-自举工作模式.md`。同时只派一个编码任务。

- **主控**（读到本文件的 Agent）：写 `ops/tasks/<ID>/TASK.md`。任务书里写死参数、路径白名单、验收命令、相关图节点、`write_graph: no`。主控验收 FEEDBACK，再刷生成器、知识库和本手记。主控默认不写设备核。
- **编码 subagent**：只改任务书白名单里的路径，在 950 上跑 `bash run.sh`，把命令、墙钟和逐向量 PASS/FAIL 写入同目录 `FEEDBACK.md`。
- 若编码 subagent 连不上 HiDevLab，角色对调：本会话写核并上机，subagent 改出任务书和验收。对调要写进当日纪要。

**FHE-NTT-07** 已交 BLOCKED。**FHE-NTT-09** 与 **FHE-NTT-10** 端点 PASS。NTT+INTT 热态约 350 µs。**D-950-ONLY**：不使用 GPU 材料。下一号是 **FHE-NTT-11**（阶段 5B：正变换单独计时）。不要再派一刀去压那 7 秒进程墙钟。不要用一个猜测的次数往下写自举核。

## 6. 拍板（继续有效）

- 实验直接上 **950PR**。
- 热路径用 **RegTensor**。论文里的 Cube INT8 矩阵 NTT 不作为 950 主路径。行 DIT 这一级目前是标量，见 §2。
- NiFHE 只供阅读。与它的 `ctx.ntt`、`check.py` 或 launch 次数不同，不算失败。
- 希望 950 上的自举性能优于 910B4，保底接近论文的精度和时延：约 10.24 bit、自举约 0.95 s、NTT 尾波约 1.13 ms。阶段 1–5 的通过线仍是数学端点。

## 7. 边界

不改 `.cursor/skills/` 和 `.cursor/rules/`。不把核写进 `examples/`。未获用户当次明确指令，不提交、不推送、不开分支。
