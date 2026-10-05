# F204 · ML-DSA cube-Verify · 工程教训（知识库）

**日期**：2026-10-05  
**范围**：`probe-f204-cube-verify-device-{44,65,87}` · CT `T-MLDSA-CUBE-VERIFY-WAVE`  
**相关**：Sign/KeyGen 同构教训可复用；γ 双叉禁硬套。

## 1. 相位机（4 墙）

```text
lead: VerPrep（UnpackPk/Sig · ‖z‖∞ · μ · SampleInBall · t1<<=D）→ ctrl
ALL:  BroadcastReadCtrl；早拒 → WriteOk(1) 同退（禁 SyncAll 分歧）
ALL:  CubeNTT(z) · CubeNTT(c) · CubeNTT(t1)
lead: Â·ẑ − ĉ⊙t̂1（Host A_expand）
ALL:  CubeINTT(w)
lead: UseHint → w1Encode → H(μ‖w1)≟c̃ → ok.bin
```

| 参数组 | (k,ℓ) | γ₂ UseHint | ĉ | Cube 墙 poly 数 |
|--------|-------|------------|---|-----------------|
| 44 | (4,4) | **/88**（a1∈0..43） | 32 | ≤4 |
| 65 | (6,5) | **/32**（a1∈0..15） | 48 | ≤6 |
| 87 | (8,7) | **/32** | 64 | ≤8 |

业务 poly 均 ≤16 → **无需** Sign-65 的 sk 16+1 拆墙。

## 2. 硬约束（承 Sign/KeyGen）

| 项 | 做法 | 反例 |
|----|------|------|
| Cube 叶子 | KeyGen-like **plain inline** | `ASCENDC_NOINLINE` 墙 → SIM SyncAll 挂死 |
| userWs | Host 预清 · 每墙新槽环回 | 设备清 10MiB |
| ExpandA | Host `A_expand.bin` | 设备每轮 SHAKE ExpandA 拖死 |
| 早拒 | 全核同序读 ctrl 后同退 | 部分核跳过墙 → SyncAll 分歧 |
| γ | 44≠65/87 打包与 UseHint | 硬套 /88↔/32 |

## 3. 栈与 GM

- SIM AIV 栈限 32KiB：`VerPrep` / `VerMatvec` / `VerFinish` **noinline**；热 poly 走 `kWsTmp*`。
- 禁 `__gm__` 原地 RMW（与 aiv Verify 同）；pack/unpack 本地缓冲再写 GM。

## 4. 验收

- 最低：ACVP SigVer internal · **accept + reject** 各一 · CPU + SIM。
- 记 tick 分记；禁用 diag 非 0 冒充 ACVP。

## 5. 未做

- NPU 真机；`examples/` incubating/stable；升 \(\Gamma\)（retrospective · 待用户）。
