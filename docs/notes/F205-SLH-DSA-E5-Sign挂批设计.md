# E5 Sign 挂批设计（`C-SLHDSA-SIGN-VEC-SIM`）

## 已完成（E5a 预备砖）

`SLH_PROBE=sign_dispatch`：同核串行挂 **WOTS leaf0 批** + **FORS 叶子批**。

| 环境 | 结果 | tick |
|------|------|-----:|
| CPU 128f | PASS | — |
| SIM 128f | PASS | **3770669** |

≈ E3(3322365)+E4(430590)；差额为双段 TPipe 开销。  
**非**完整 `SignInternal`（无 FORS auth path / XMSS HT）；**不**关闭 `SIGN-VEC-SIM`。

## 关闭判据（仍待）

1. 在 `probe-f205-slhdsa-shake-device` 的 `SignInternal` 骨架上：
   - WOTS：`len` 路同一步 PRF/F 收批（禁跨 chain 深度）
   - FORS：同层叶子 / 同层 `ShakeH` 收批（禁跨层）
2. CPU+SIM σ vs liboqs accept
3. SIM Total tick 对照标量 Sign（Sign SIM 粗估 ≫ Verify，可能数十小时）

## 建议路径

| 步 | 内容 | 风险 |
|----|------|------|
| E5b | device：`ForsSign` 的 k 路 PRF 先批；auth 仍标量 | 中 |
| E5c | device：XMSS/WOTS 同层批 | 高（UB/栈） |
| E5d | 全 Sign CPU vs liboqs | 中 |
| E5e | Sign SIM（需超大预算）或仅 Verify 批路径作旁证 | 极高 wall |

机时未开时：**先 E5b–E5d CPU**；SIM 另排。
