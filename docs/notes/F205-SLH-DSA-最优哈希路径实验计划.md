# SLH 哈希路径最优实现 — 实验计划与收口

**状态：已收敛（2026-10-09）**  
结论纪要：[`qa/2026-10/2026-10-09-SLH-DSA-最优哈希路径结论.md`](../../qa/2026-10/2026-10-09-SLH-DSA-最优哈希路径结论.md)

## 决策树执行结果

| 步 | 动作 | 结果 |
|----|------|------|
| P1 | OneShot→PermuteFast（device+探针） | CPU 全绿；Bridge SIM **+2.5%** vs Chain；FORS/WOTS ≈持平 |
| P2 | 全矩阵 OneShot vs PI | **三场景 OneShot 最优**；PI +6%～+21% |
| P3 | Bridge OneShot 去中间拷贝 | tick **202421**（再 **-12%** vs 拷贝 Fast） |
| P4 | 锁定默认 | 批开关 OFF；device 保持 OneShot+Fast |
| P5 | 落盘 | 本文件 + qa 结论；本地 commit；不 push |

## 停止条件（已满足）

可断言：**SIM 最优实现 = 栈上 `Shake256OneShotSafe`（PermuteFast）**；批 ProcessInline 不作默认。
