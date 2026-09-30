# ML-DSA-65 Verify_internal · 参数影响与缺项（Expand）

**CT**：`T-MLDSA-65-VERIFY` · route=aiv-ntt  
**参照**：已交付 `T-MLDSA-87-VERIFY`（Stop）+ 本会话 `T-MLDSA-65-SIGN`（Stop）  
**日期**：2026-09-30

---

## 1. 对照表

| 符号 | 87 | 65 | Verify 消费？ | 相对 87 |
|------|----|----|---------------|---------|
| \((k,\ell)\) | (8,7) | **(6,5)** | 是 | 维数变 |
| \(\eta\) | 2 | **4** | **否**（无 sk） | — |
| \(\gamma_1\) | \(2^{19}\) | \(2^{19}\) | \(\|z\|_\infty\) 界 | **算法同构** |
| \(\gamma_2\) | \((q-1)/32\) | \((q-1)/32\) | UseHint / w1Encode | **算法同构** |
| \(\tau\) | 60 | **49** | SampleInBall | **算法界变** |
| \(\beta\) | 120 | **196** | \(\gamma_1-\beta\) | 界变 |
| \(\omega\) | 75 | **55** | hint decode | 布局变 |
| \(\|\tilde{c}\|\) | 64 | **48** | ĉ 比对 | 长度变 |
| pk / σ | 2592 / 4627 | **1952 / 3309** | pkDecode / sigDecode | 尺寸变 |

---

## 2. 算子切片（本 \(T\) 用到）

Alg.8 `Verify_internal(pk, M', σ)`：

```text
sigDecode → ‖z‖∞ 检查 → H(pk)→tr → H(tr‖M')→μ
→ SampleInBall(ĉ) → NTT(c) → ExpandA(ρ)
→ w ← INTT(Â◦NTT(z) − ĉ◦NTT(t1·2^d))
→ w1 ← UseHint(h,w) → ĉ' ← H(μ‖w1Encode(w1))
→ accept iff ĉ=ĉ'
```

**相对 Sign**：无 rejection 环、无 ExpandMask、无 skDecode。  
**不进本 Dep\***：ExpandMask；44 Verify；Alg.3 ctx 上核；incubating/stable。

---

## 3. 能力分类

### 可挂靠（已 `tests_ok`；非直接 reuse 钉死 87 维数的 API）

| id | 理由 |
|----|------|
| `C-DSA-VERIFY-BOUNDARY` | NPU=Verify_internal；Host=Alg.3 |
| `C-DSA-ROUNDING` | γ₂=/32 **同 87**；UseHint Host 已证 |
| `C-DSA-MOD-Q` / `C-DSA-AIV-NTT` / `C-DSA-AIV-INTT` / `C-DSA-NTT` | \(q,n\) |
| `C-DSA65-PARAM-CARD` / `C-DSA65-PACK-KEY` / `C-DSA65-PACK-SIG` | 65 Sign/KeyGen 链 |
| `C-DSA65-EXPAND-A` / `C-DSA65-SAMPLE-IN-BALL` | 65 Sign 已 Host 证 |
| `C-SHAKE-XOF` / `C-BUILD-MODE` | 基础设施 |
| `X-NO-NTT-MATMUL` | Forbidden |

### 须重证（同构算法 · 维数/界变 · **禁改 87 常量冒充**）

| 拟 id | 相对 87 钉死点 |
|-------|----------------|
| `C-DSA65-VERIFY-INTERNAL` | 顶层 Host→Device；`f204_verify_internal` 钉 `(8,7)/pk=2592/σ=4627/ĉ=64` |

积木层（ExpandA / SampleInBall / Pack*）已在 Sign 刀 `tests_ok`；本 \(T\) **不重开**原语探针，只开顶层 Verify。

### 须新开算法分支（本 \(T\) **无**；γ₁/γ₂ 同 87）

44 Verify 的 γ₁=2¹⁷ / γ₂=/88 **不在本 T**。

### 禁硬套清单

- 禁止改 `library/shared/f204_verify_internal/params.hpp` 的 87 常量冒充 65  
- 禁止改 `probe-f204-aiv-ntt-verify-{host,device}/`（87）目录改参  
- 禁止把 `C-DSA87-VERIFY-INTERNAL` reuse 为 65 已覆盖  
- 禁止把 ExpandMask / Sign rejection 塞进本 Dep*

---

## 4. MinimalFill（\(M_{\mathrm{probe}}\) 优先序）

```text
1. C-DSA65-VERIFY-INTERNAL Host（ACVP SigVer · ML-DSA-65）
2. C-DSA65-VERIFY-INTERNAL Device（Gather aiv-ntt · 对齐 87 E2 默认）
```

队首：**`C-DSA65-VERIFY-INTERNAL`**（先 Host）

---

## 5. 修订

| 日期 | 变更 |
|------|------|
| 2026-09-30 | Expand 初稿 |
