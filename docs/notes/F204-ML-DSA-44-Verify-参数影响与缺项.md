# ML-DSA-44 Verify_internal · 参数影响与缺项（Expand）

**CT**：`T-MLDSA-44-VERIFY` · route=aiv-ntt  
**参照**：已交付 `T-MLDSA-87-VERIFY` / `T-MLDSA-65-VERIFY`（Stop）+ `T-MLDSA-44-SIGN`（Stop）  
**日期**：2026-09-30  
**工作目录**：`main` only；禁开分支；未授权禁 push

---

## 1. 对照表

| 符号 | 87 | 65 | 44 | Verify 消费？ | 相对 87/65 |
|------|----|----|----|---------------|------------|
| \((k,\ell)\) | (8,7) | (6,5) | **(4,4)** | 是 | 维数变 |
| \(\eta\) | 2 | 4 | 2 | **否**（无 sk） | — |
| \(\gamma_1\) | \(2^{19}\) | \(2^{19}\) | **\(2^{17}\)** | \(\|z\|_\infty\) / PackZ | **算法分支异** |
| \(\gamma_2\) | \((q-1)/32\) | \((q-1)/32\) | **\((q-1)/88\)** | UseHint / w1Encode | **算法分支异** |
| \(\tau\) | 60 | 49 | **39** | SampleInBall | 界变 |
| \(\beta\) | 120 | 196 | **78** | \(\gamma_1-\beta\) | 界变 |
| \(\omega\) | 75 | 55 | **80** | hint decode | 布局变 |
| \(\|\tilde{c}\|\) | 64 | 48 | **32** | ĉ 比对 | 长度变 |
| pk / σ | 2592 / 4627 | 1952 / 3309 | **1312 / 2420** | pkDecode / sigDecode | 尺寸变 |
| `POLYZ` / `POLYW1` | 640 / 128 | 640 / 128 | **576 / 192** | pack | γ 双叉 |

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
**不进本 Dep\***：ExpandMask；65；Alg.3 ctx 上核；incubating/stable。

---

## 3. 能力分类

### 可挂靠（已 `tests_ok`；非 reuse 钉死 87/65 γ 的 API）

| id | 理由 |
|----|------|
| `C-DSA-VERIFY-BOUNDARY` | NPU=Verify_internal；Host=Alg.3 |
| `C-DSA-SIGN-BOUNDARY` | 边界对照（Dep* 惯例） |
| `C-DSA87-PARAM-CARD` / `C-DSA44-PARAM-CARD` | 参数卡 |
| `C-DSA44-ROUNDING` | γ₂=/88 · **Sign 已证**（禁挂靠 `C-DSA-ROUNDING`） |
| `C-DSA44-EXPAND-A` / `C-DSA44-SAMPLE-IN-BALL` | Sign 已 Host 证 |
| `C-DSA44-PACK-KEY` / `C-DSA44-PACK-SIG` | Sign/KeyGen 链 · σ=2420 |
| `C-DSA-MOD-Q` / `C-DSA-AIV-NTT` / `C-DSA-AIV-INTT` / `C-DSA-NTT` | \(q,n\) |
| `C-SHAKE-XOF` / `C-BUILD-MODE` | 基础设施 |
| `X-NO-NTT-MATMUL` | Forbidden |

### 须重证（同构算法 · 维数/γ 双叉 · **禁改 87/65 常量冒充**）

| 拟 id | 相对 87/65 钉死点 |
|-------|-------------------|
| `C-DSA44-VERIFY-INTERNAL` | 顶层 Host→Device；`f204_verify_internal` 钉 `(8,7)/pk=2592/σ=4627/ĉ=64`；`*_65` 钉 `(6,5)/1952/3309/48` |

积木层（ROUNDING / ExpandA / SampleInBall / Pack*）已在 44-Sign 刀 `tests_ok`；本 \(T\) **不重开**原语探针，只开顶层 Verify。

### 须新开算法分支（本 \(T\) 无新原语；γ 双叉积木已由 Sign 开齐）

相对 65-Verify：65 可挂靠 `C-DSA-ROUNDING`（γ₂=/32）；44 **必须**挂靠 `C-DSA44-ROUNDING`（/88）。

### 禁硬套清单

- 禁止改 `library/shared/f204_verify_internal/` / `_65/` 常量冒充 44  
- 禁止改 `probe-f204-aiv-ntt-verify-{host,device}/` 或 `*-65/` 改参  
- 禁止把 `C-DSA87-VERIFY-INTERNAL` / `C-DSA65-VERIFY-INTERNAL` reuse 为 44 已覆盖  
- 禁止把 `C-DSA-ROUNDING`（γ₂=/32）标为 44 Verify 已覆盖  
- 禁止把 ExpandMask / Sign rejection 塞进本 Dep*

---

## 4. MinimalFill（\(M_{\mathrm{probe}}\) 优先序）

```text
1. C-DSA44-VERIFY-INTERNAL Host（ACVP SigVer · ML-DSA-44）
2. C-DSA44-VERIFY-INTERNAL Device（Gather aiv-ntt · 对齐 87/65 E2 默认）
```

队首（现行）：**`C-DSA44-VERIFY-INTERNAL`**（先 Host）

---

## 5. 修订

| 日期 | 变更 |
|------|------|
| 2026-09-30 | Expand 初稿（main） |
