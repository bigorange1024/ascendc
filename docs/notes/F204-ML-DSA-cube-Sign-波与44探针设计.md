# F204 · ML-DSA Sign · cube-ntt 波（W3）· 44 首刀设计

**日期**：2026-10-03  
**CT**：`T-MLDSA-CUBE-SIGN-WAVE` · `minimal_fill_head=C-DSA44-SIGN-CUBE`  
**顺序**：44 → 65 → 87（**测通一个再开下一个**）  
**禁**：aiv-ntt；双主人共享 Cube；`examples/` Write；擅自 commit/push

## 目标

`C-DSA44-SIGN-CUBE`：设备 `Sign_internal(sk, M', rnd) → σ`，route=**cube-ntt**，1 MIX≈1 用例。

| 对拍 | 最低 |
|------|------|
| ACVP | ML-DSA-44 · internal · deterministic · tg8 首向量 |
| CPU | PASS · σ=2420B |
| SIM | PASS · 记 Total tick |

## 相对 aiv Sign-44

| 项 | aiv-ntt device-44 | cube |
|----|-------------------|------|
| NTT/INTT | Gather / 标量 | **CubeNtt** + fwd/inv LUT |
| 任务类型 | AIV_ONLY | **MIX_AIC_1_2** · `blockDim=16` |
| Host launch | 1 | 1（拒采环在设备内） |
| Decompose γ₂ | 标量 /88 | **同**（禁套 /32） |

## 设备相位（`sig_fused_1`）

```text
AIV0: UnpackSk → s1,s2,t0（系数域）；μ,ρ'
ALL:  CubeNTT batch12 (s1‖s2‖t0) pad16 → ŝ1,ŝ2,t̂0
loop:
  AIV0: ExpandMask y
  ALL:  CubeNTT(y ℓ=4)
  AIV0: ExpandA·ẑ → acc；Reduce32
  ALL:  CubeINTT(acc k=4)
  AIV0: Decompose/88；H→c̃；SampleInBall c
  ALL:  CubeNTT(c)
  AIV0: ĉ⊙ŝ1；…；范数 → rej?
  ALL:  CubeINTT(ĉ⊙ŝ1)；AIV0: z←y+…
  ALL:  CubeINTT(ĉ⊙ŝ2)；AIV0: w0←…
  ALL:  CubeINTT(ĉ⊙t̂0)；AIV0: hint；PackSig | rej
```

相位墙：`SyncAll` + lead flush + **全 AIV** `FlushAivEntireDataCache`（承 KeyGen）。  
拒采：GM `ctrl` 字；全核读后 `continue`/`break`。

## 参数影响（开 65/87 前再填）

| 项 | 44 | 65 | 87 |
|----|----|----|-----|
| (k,ℓ) | (4,4) | (6,5) | (8,7) |
| γ₁ | 2¹⁷ | 2¹⁹ | 2¹⁹ |
| γ₂ | /88 | /32 | /32 |
| σ | 2420 | 3309 | 4627 |

禁 87 硬套 44（γ 双叉）。

## 探针

`ascendc-tests/probe-f204-cube-sign-device-44/`
