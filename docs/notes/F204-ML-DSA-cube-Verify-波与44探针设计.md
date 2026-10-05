# F204 · ML-DSA Verify · cube-ntt 波（W4）· 44 首刀设计

**日期**：2026-10-04  
**CT**：`T-MLDSA-CUBE-VERIFY-WAVE` · `minimal_fill_head=C-DSA44-VERIFY-CUBE`  
**顺序**：44 → 65 → 87（**测通一个再开下一个**）  
**禁**：aiv-ntt；双主人共享 Cube；`examples/` Write；擅自分叉

## 目标

`C-DSA44-VERIFY-CUBE`：设备 `Verify_internal(pk, M', σ) → {0,1}`，route=**cube-ntt**，1 MIX≈1 用例。

| 对拍 | 最低 |
|------|------|
| ACVP | ML-DSA-44 · SigVer · internal · tg8 · **accept + reject** 各一 |
| CPU | PASS · ok.bin 对拍 |
| SIM | PASS · 记 Total tick（accept/reject 分记） |

## 相对 aiv Verify-44

| 项 | aiv-ntt device-44 | cube |
|----|-------------------|------|
| NTT/INTT | Gather | **CubeNtt** + fwd/inv LUT |
| 任务类型 | AIV_ONLY · blockDim=1 | **MIX_AIC_1_2** · blockDim=16 |
| Host launch | 1 | 1 |
| UseHint γ₂ | /88 标量 | **同**（禁套 /32） |

## 设备相位（`ver_fused_1`）

```text
lead: UnpackPk / UnpackSig；‖z‖∞；μ；SampleInBall c；t1<<=D
      早拒 → ctrl=1（全核 SyncAll 后同退）
ALL:  CubeNTT(z ℓ=4)
ALL:  CubeNTT(c)
ALL:  CubeNTT(t1 k=4)
lead: Â·ẑ − ĉ⊙t̂1 → w（Host 预填 Â）
ALL:  CubeINTT(w k=4)
lead: UseHint/88；w1Encode；H(μ‖w1)≟c̃ → ok.bin
```

承 Sign-44 硬教训：Cube 叶子 **plain inline**；Host `A_expand.bin`；禁设备清 10MiB userWs。

## 参数影响（开 65/87 前再填细表）

| 项 | 44 | 65 | 87 |
|----|----|----|-----|
| (k,ℓ) | (4,4) | (6,5) | (8,7) |
| γ₁ / γ₂ | 2¹⁷ · /88 | 2¹⁹ · /32 | 2¹⁹ · /32 |
| pk / σ | 1312 / 2420 | 1952 / 3309 | 2592 / 4627 |

禁 65/87 硬套 44（γ 双叉）。65/87 的 t1 批与 sk 批类似：单墙 poly 数 ≤16 可 pad；>16 则分墙。

## 探针

| 参数组 | 目录 | 状态 |
|--------|------|------|
| 44 | `ascendc-tests/probe-f204-cube-verify-device-44/` | **CPU+SIM ACVP PASS**（accept tick 2106910 · reject 2329598） |
| 65 | `ascendc-tests/probe-f204-cube-verify-device-65/` | **CPU+SIM ACVP PASS**（accept tick 2897088 · reject 2530317） |
| 87 | `ascendc-tests/probe-f204-cube-verify-device-87/` | **CPU+SIM ACVP PASS**（accept tick 3548417 · reject 3488891） |

## 实证摘要（2026-10-04）

- 4 Cube 墙：NTT(z) / NTT(c) / NTT(t1) / INTT(w)；Host `A_expand.bin`
- 早拒：`BroadcastReadCtrl` 后全核同退写 `ok=1`
- 44 UseHint **/88**；65/87 UseHint **/32**（禁互套）
- 波序完成：KeyGen → Sign → **Verify**（cube-ntt · 三参数组）
