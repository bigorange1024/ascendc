# ML-DSA-65 Sign_internal · 参数影响与缺项（Expand）

**CT**：`T-MLDSA-65-SIGN` · route=aiv-ntt  
**参照**：已交付 `T-MLDSA-87-SIGN`（Stop）+ 本会话 `T-MLDSA-65-KEYGEN`（Stop）  
**日期**：2026-09-30

---

## 1. 对照表

| 符号 | 87 | 65 | Sign 消费？ | 相对 87 |
|------|----|----|------------|---------|
| \((k,\ell)\) | (8,7) | **(6,5)** | 是 | 维数变 |
| \(\eta\) | 2 | **4** | skDecode | KeyGen 已证 pack |
| \(\gamma_1\) | \(2^{19}\) | \(2^{19}\) | ExpandMask | **算法同构** |
| \(\gamma_2\) | \((q-1)/32\) | \((q-1)/32\) | Decompose | **算法同构** |
| \(\tau\) | 60 | **49** | SampleInBall | **算法界变** |
| \(\beta\) | 120 | **196** | \(\|z\|_\infty<\gamma_1-\beta\) | 界变 |
| \(\omega\) | 75 | **55** | hint pack | 布局变 |
| \(\|\tilde{c}\|\) | 64 | **48** | challenge 哈希 | 长度变 |
| σ | 4627 | **3309** | PackSig | 总长变 |

---

## 2. 算子切片（本 \(T\) 用到）

Sign_internal：skDecode → ExpandA → ExpandMask → NTT → 矩阵点积 → Decompose/HighBits → \(\tilde{c}\) → SampleInBall → \(z\leftarrow y+c\cdot s_1\) → LowBits/MakeHint → PackSig；rejection 用 \(\beta,\omega\)。

**不进本 Dep\***：Verify；γ₂=/88（44）；Alg.2 ctx 上核。

---

## 3. 能力分类

### 可挂靠（已 `tests_ok`；非直接 reuse 钉死 87 维数的 API）

| id | 理由 |
|----|------|
| `C-DSA-SIGN-BOUNDARY` | NPU=Sign_internal 决策 |
| `C-DSA-ROUNDING` | γ₂=/32 **同 87**；库无钉 \(k\) |
| `C-DSA-MOD-Q` / `C-DSA-AIV-NTT` / `C-DSA-AIV-INTT` / `C-DSA-NTT` | \(q,n\) |
| `C-DSA65-PARAM-CARD` / `C-DSA65-PACK-KEY` / `C-DSA65-KEYGEN` | 65 KeyGen 链 |
| `C-SHAKE-XOF` / `C-BUILD-MODE` | 基础设施 |
| `X-NO-NTT-MATMUL` | Forbidden |

### 须重证（同构算法 · 维数/界变 · **禁改 87 常量冒充**）

| 拟 id | 相对 87 钉死点 |
|-------|----------------|
| `C-DSA65-EXPAND-A` | `f204_expand_a` 钉 `(8,7)` |
| `C-DSA65-EXPAND-MASK` | `f204_expand_mask` 钉 `ℓ=7`（γ₁ 同） |
| `C-DSA65-SAMPLE-IN-BALL` | `f204_sample_in_ball` 钉 `τ=60,ĉ=64` |
| `C-DSA65-PACK-SIG` | `f204_pack_sig` 钉 `σ=4627,ω=75,ĉ=64` |
| `C-DSA65-SIGN-INTERNAL` | 顶层 Host→Device |

### 须新开算法分支（本 \(T\) **无**；γ₁/γ₂ 同 87）

44 Sign 的 γ₁=2¹⁷ / γ₂=/88 **不在本 T**。

### 禁硬套清单

- 禁止改 `library/shared/f204_{expand_a,expand_mask,sample_in_ball,pack_sig}/params.hpp` 的 87 常量冒充 65  
- 禁止改 `probe-f204-aiv-ntt-sign-{host,device}/`（87）目录改参  
- 禁止把 `C-DSA-SAMPLE-IN-BALL`（τ=60）标为 65 已覆盖  
- 禁止把 `C-DSA-PACK-SIG`（4627B）reuse 为 65 σ=3309

---

## 4. MinimalFill（\(M_{\mathrm{probe}}\) 优先序）

```text
1. C-DSA65-PACK-SIG          # Host σ 往返；ROUNDING 已 infer
2. C-DSA65-SAMPLE-IN-BALL    # τ=49 · ĉ=48
3. C-DSA65-EXPAND-MASK       # ℓ=5 · γ₁=2¹⁹
4. C-DSA65-EXPAND-A          # (6,5) 矩阵
5. C-DSA65-SIGN-INTERNAL Host（ACVP SigGen-65）
6. C-DSA65-SIGN-INTERNAL Device（Gather aiv-ntt）
```

队首：**`C-DSA65-PACK-SIG`**

---

## 5. 修订

| 日期 | 变更 |
|------|------|
| 2026-09-30 | Expand 初稿 |
