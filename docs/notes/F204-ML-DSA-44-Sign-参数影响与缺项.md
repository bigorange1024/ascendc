# ML-DSA-44 Sign_internal · 参数影响与缺项（Expand）

**CT**：`T-MLDSA-44-SIGN` · route=aiv-ntt  
**参照**：已交付 `T-MLDSA-87-SIGN` / `T-MLDSA-65-SIGN`（Stop）+ `T-MLDSA-44-KEYGEN`（Stop）  
**日期**：2026-09-30  
**工作目录**：`main` only；禁开分支；未授权禁 push

---

## 1. 对照表

| 符号 | 87 | 65 | 44 | Sign 消费？ | 相对 87/65 |
|------|----|----|----|------------|------------|
| \((k,\ell)\) | (8,7) | (6,5) | **(4,4)** | 是 | 维数变 |
| \(\eta\) | 2 | 4 | **2** | skDecode | KeyGen 已证 pack |
| \(\gamma_1\) | \(2^{19}\) | \(2^{19}\) | **\(2^{17}\)** | ExpandMask / PackZ | **算法分支异** |
| \(\gamma_2\) | \((q-1)/32\) | \((q-1)/32\) | **\((q-1)/88\)** | Decompose/UseHint | **算法分支异** |
| \(\tau\) | 60 | 49 | **39** | SampleInBall | 界变 |
| \(\beta\) | 120 | 196 | **78** | \(\|z\|_\infty\) | 界变 |
| \(\omega\) | 75 | 55 | **80** | hint | 布局变 |
| \(\|\tilde{c}\|\) | 64 | 48 | **32** | challenge | 长度变 |
| σ | 4627 | 3309 | **2420** | PackSig | 总长变 |
| `POLYZ` / `POLYW1` | 640 / 128 | 640 / 128 | **576 / 192** | pack | γ 双叉 |

---

## 2. 算子切片（本 \(T\) 用到）

Sign_internal：skDecode → ExpandA → ExpandMask → NTT → 点积 → Decompose/HighBits → \(\tilde{c}\) → SampleInBall → \(z\leftarrow y+c\cdot s_1\) → LowBits/MakeHint → PackSig。

**不进本 Dep\***：Verify；65；Alg.2 ctx 上核；η=4。

---

## 3. 能力分类

### 可挂靠（已 `tests_ok`；非 reuse 钉死 87/65 γ 的 API）

| id | 理由 |
|----|------|
| `C-DSA-SIGN-BOUNDARY` | NPU=Sign_internal |
| `C-DSA-MOD-Q` / `C-DSA-AIV-NTT` / `C-DSA-AIV-INTT` / `C-DSA-NTT` | \(q,n\) |
| `C-DSA44-PARAM-CARD` / `C-DSA44-PACK-KEY` / `C-DSA44-KEYGEN` | 44 KeyGen 链 |
| `C-SHAKE-XOF` / `C-BUILD-MODE` / `C-FAIL-FALSE-GREEN` | 基础设施 |
| `X-NO-NTT-MATMUL` | Forbidden |

### 须新开（γ 双叉 · **禁挂靠** `C-DSA-ROUNDING` / 87·65 ExpandMask·PackSig）

| 拟 id | 钉死点 |
|-------|--------|
| `C-DSA44-ROUNDING` | `f204_rounding` 钉 γ₂=/32；须 /88 独立库+探针 |
| `C-DSA44-EXPAND-MASK` | `f204_expand_mask` 钉 γ₁=2¹⁹·ℓ=7；须 2¹⁷·ℓ=4 |
| `C-DSA44-PACK-SIG` | `f204_pack_sig` 钉 γ₁=2¹⁹ / POLYW1=128 / σ=4627 |
| `C-DSA44-SAMPLE-IN-BALL` | τ=39 · ĉ=32（≠60/49） |
| `C-DSA44-EXPAND-A` | 矩阵 (4,4) |
| `C-DSA44-SIGN-INTERNAL` | 顶层 Host→Device |

### 须重证（同构维数）

ExpandA / SampleInBall：算法同构但维数/界变 → 上表已列独立 id。

### 禁硬套清单

- 禁止改 `library/shared/f204_{rounding,expand_mask,pack_sig,sample_in_ball,expand_a}/` 的 87 常量冒充 44  
- 禁止改 `f204_*_65/` 冒充 44  
- 禁止改 `probe-f204-aiv-ntt-sign-{host,device}/` 或 `*-65/` 改参  
- 禁止把 `C-DSA-ROUNDING`（γ₂=/32）标为 44 已覆盖  
- 禁止把 `C-DSA-EXPAND-MASK` / `C-DSA-PACK-SIG`（2¹⁹）reuse 为 44

---

## 4. MinimalFill（\(M_{\mathrm{probe}}\) 优先序）

```text
1. C-DSA44-ROUNDING         # γ₂=/88 · 须新开（队首）
2. C-DSA44-PACK-SIG         # σ=2420 · POLYZ=576 · POLYW1=192
3. C-DSA44-EXPAND-MASK      # γ₁=2¹⁷ · ℓ=4
4. C-DSA44-SAMPLE-IN-BALL   # τ=39 · ĉ=32
5. C-DSA44-EXPAND-A         # (4,4)
6. C-DSA44-SIGN-INTERNAL Host（ACVP SigGen-44）
7. C-DSA44-SIGN-INTERNAL Device（Gather aiv-ntt）
```

队首（现行）：**收束** — Host ACVP×30 + Device SIM tick **6732003**；`tests_ok=true`；待 Archive → Stop

---

## 5. 修订

| 日期 | 变更 |
|------|------|
| 2026-09-30 | Expand 初稿（main） |
