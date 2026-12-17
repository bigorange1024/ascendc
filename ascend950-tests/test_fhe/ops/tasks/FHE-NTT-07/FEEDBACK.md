# FEEDBACK FHE-NTT-07

## 结果摘要
- outcome: BLOCKED
- one_liner: 论文写出了两套塔数和 Han–Ki / 双素数方案，没有素数整数值，也没有自举 EvalMod 的次数。
- 上机: 未做。本刀不需要 950。

## 论文里已经写明的（`F-PAPER-COUNTS`）

来源：`library/documents/NPUFHE-Ascend-CKKS-2026.pdf`，2026-12-17 用 `pdftotext -layout` 抽出后核对。

| 格子 | 值 | 出处 |
|------|----|------|
| 实现 | OpenFHE 1.5.1，CANN 8.3.RC1.alpha001，910B4 | §5.1 |
| 模数形态 | 28 bit 剩余，\(2N\mid(q-1)\) | §2、§5.3.1 |
| rescale | 双素数，\(d=2\) | §2.1 |
| 自举方案名 | Han–Ki | §5.1 |
| 评估节计数 | \(N=65536\)，\(L=46\)，\(\beta=3\)，\(K=16\)，全槽，一次自举 | §5.1 |
| 自举出口 | CPU 与 NPU 的输出密文都保留 22 个 Q 基 RNS limb | §5.2.3 |
| 动机 / 消融计数 | \(N=65536\)，\(L=40\)，\(K=14\)，\(\beta=3\) | §3.3、§5.3.2 |
| 精度口径 | \(-\log_2\varepsilon_{\max}\)，NPU 10.24 bit，CPU 10.60 bit / 294.83 s | 表 5 |

表 1 的 Set-A 到 Set-F 最大 \(N=2^{16}\)，只用于 NTT 与同态算子比较，不是这条自举链。

## 仍然空着的列

`Q-EXPORT-QP`：

- 每条 \(q\) 的整数值和顺序
- 每条 \(p\) 的整数值、顺序和位宽
- 每条 \(q\) 是否都落在 \((2^{27},2^{28})\)
- scale
- 各阶段保留塔数（ModRaise、CoeffsToSlots、EvalMod、SlotsToCoeffs）。22 个 limb 只说明出口
- 评估节的 \(L=46,K=16\) 与动机/消融节的 \(L=40,K=14\) 用哪一套

`Q-EXPORT-EVALMOD`：

- Chebyshev 系数
- 多项式次数
- 倍角次数
- pre、post、correction、correctionFactor
- 旋转索引

ResNet-20 的 59 次 Chebyshev 是网络激活，区间 \([-1,1]\)，消耗 7 个逻辑层。它不是自举 EvalMod。任务书里的 55/60 bit、dnum=4、budget=[3,3] 是另一套历史参数，任务书自己也要求从运行上下文导出，不能填进论文链。

## 停在这里的原因

必填列没有出处。不猜次数，也不自行生成一组素数来代替论文链。2026-12-17 用户拍板不从 GPU 参考程序补这张表。下一刀回到 950 上已锁定素数的 NTT 性能。
