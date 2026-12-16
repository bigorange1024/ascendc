# AGENT_HANDOFF

**日期**：2026-12-16  
**分支 / tip**：`main` 工作区有未提交改动（未获指令，不提交、不推送）  
**当日刀**：阶段 1 到 5 已在 950PR 上通过。系列停在自举门前：Q/P 与 EvalMod 次数还没列出。

## ★ 接班（先做这个）

不要再探活空转，也不要把 PQC 图当成下一刀。不要接着写自举、rescale 或 EvalMod。

FHE-NTT-02 到 FHE-NTT-06 的 FEEDBACK 都是 PASS。对照是 `scripts/host_math_ntt_intt.py`。四条向量：`all_zero`、`one_half`、`one_q_minus_one`、`random`。正变换在该素数的 [0,q)，逆变换回到原系数。跑完 `npu-smi`：Ascend950PR，Health OK，Util 0%，无进程。

| 阶段 | 墙钟 | 结果 |
|------|------|------|
| 1 端点 | 7.215s | 与 Host 相同 |
| 2 列懒约减 | 8.002s | `Q-LAZY-VS-BIT` 关闭 |
| 3 列根并进广播 | 8.041s | `start%4==2` 的差乘 stage 1 第 1 号根，length=4 用 w=1 |
| 4 行写出规则 | 8.205s | 六级标量，不用 Gather |
| 5 两素数 | 14.646s | 134348801、135135233 |
| 5 四素数 | 29.027s | 再加 136314881、138412033 |

实现在 `ascend950-tests/test_fhe/src/fhe_negacyclic_ntt.cpp`。单 AIV，`ASCEND_DEVICE_ID=0`。列蝶形用 RegTensor，q 由 launch 传入。差支路是 t=u+(2q-r)，写出前最多减两次。行 DIT 仍是标量。缺省 `bash run.sh` 只跑 134348801。四素数要写 `FHE_PRIMES="134348801 135135233 136314881 138412033"`。N 没有改。

CANN 9.1.0 在 `/usr/local/Ascend/cann-9.1.0`。`ascend_cann_install.info` 这块盘上没有，版本看 `cann/share/info/runtime/version.info`。

## ★ 下一刀

五段单素数实验做完了。下一刀要等 `Q-EXPORT-QP` 和 `Q-EXPORT-EVALMOD` 列出论文口径的 Q/P 与 EvalMod 次数。在那之前不写 Compact Shoup、rescale、线性变换或自举。论文的 0.95 s 与 1.13 ms 不是 950 的验收线。

| 先读 | 路径 |
|------|------|
| 四素数反馈 | `ascend950-tests/test_fhe/ops/tasks/FHE-NTT-06/FEEDBACK.md` |
| 对照程序 | `ascend950-tests/test_fhe/scripts/host_math_ntt_intt.py` |
| 知识库 | `ascend950-tests/test_fhe/docs/kb/fhe-950-知识库.md` §8 |
| 实验顺序 | `ascend950-tests/test_fhe/docs/plans/950-自举实验计划.md` |

## ★ 拍板

- 实验直接上 **950PR**。910B3 不作为本计划路径。
- **RegTensor 必用**（列蝶形）。行 DIT 这一级因 Gather/Scatter 在随机向量上整行出错，改标量，端点仍对照 Host。
- **NiFHE 只供阅读，不作为评价标准。**
- 效果参照论文 910B4 的数字不是本刀验收线。本刀验收是四条向量的端点。

## ★ 不做

不把 PQC 的 `rg-*-950.yaml` 当自举图。不改 `.cursor/skills/`。不走 `examples/` 晋级。未获指令不提交、不推送。
