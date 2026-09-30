# FIPS 204 ML-DSA-44 参数卡（实验开局 · 未锁生产）

**状态**：**实验草案**（2026-09-30）  
**现行 CT**：[`docs/specs/closure-tables/T-MLDSA-44-VERIFY.yaml`](closure-tables/T-MLDSA-44-VERIFY.yaml)  
**已收束**：[`T-MLDSA-44-KEYGEN.yaml`](closure-tables/T-MLDSA-44-KEYGEN.yaml) · [`T-MLDSA-44-SIGN.yaml`](closure-tables/T-MLDSA-44-SIGN.yaml)（Stop）  
**工作模式**：[`docs/notes/F204-ML-DSA-多参数组-aiv-ntt-工作模式.md`](../notes/F204-ML-DSA-多参数组-aiv-ntt-工作模式.md)  
**禁令**：禁零垫；禁 87/65 硬套；未 GRANTED 禁 `examples/`；**γ₁/γ₂ 双叉须独立积木**

---

## 0. 本卡服务的 \(T\)

| 项 | 值 |
|----|-----|
| 参数组 | **仅 ML-DSA-44** |
| 现行算子 | **Verify_internal**（KeyGen/Sign 已 Stop） |
| 路线 | aiv-ntt |
| 不在范围 | 65；Alg.3 ctx 上核；ExpandMask |

---

## 1. 真参数（FIPS 204 Table 2）

| 符号 | 值 | KeyGen | Sign | Verify |
|------|-----|--------|------|--------|
| \(q,n,d\) | 8380417 / 256 / 13 | ✓ | ✓ | ✓ |
| \((k,\ell)\) | **(4, 4)** | ✓ | ✓ | ✓ |
| \(\eta\) | **2** | ✓ | skDecode | — |
| \(\tau\) | **39** | — | ✓ | ✓ |
| \(\beta\) | **78** | — | ✓ | \(\gamma_1-\beta\) |
| \(\gamma_1\) | **\(2^{17}\)** | — | ✓ | \(\|z\|_\infty\) |
| \(\gamma_2\) | **\((q-1)/88=95232\)** | — | ✓ | UseHint |
| \(\omega\) | **80** | — | ✓ | hint |
| \(\|\tilde{c}\|\) | **32** | — | ✓ | ✓ |

### 尺寸

| 项 | 字节 |
|----|------|
| pk / sk | **1312** / **2560** |
| `POLYZ` / `POLYW1` | **576** / **192**（γ₁=2¹⁷ · γ₂=/88） |
| `POLYH` | \(\omega+k=84\) |
| **σ** | **2420** = \(32+4\cdot576+84\) |

---

## 2. Verify I/O（设备 · 现行）

| 项 | 规格 |
|----|------|
| 输入 | `pk[1312]`，`M'[mlen]`，`sig[2420]`，`mlen` |
| 输出 | accept / reject（设备侧约定：与 87/65 E2 探针同构） |
| Launch | 1-launch · AIV_ONLY · blockDim=1（Probe） |

Host：Alg.3 拼 \(M'\)（见 `C-DSA-VERIFY-BOUNDARY`）。

---

## 3. Sign I/O（已 Stop）

| 项 | 规格 |
|----|------|
| 输入 | `sk[2560]`，`M'[mlen]`，`rnd[32]`，`mlen` |
| 输出 | `sig[2420]` |

---

## 4. KeyGen I/O（已 Stop）

| 项 | 规格 |
|----|------|
| 输入 | ξ（32B） |
| 输出 | pk 1312 · sk 2560 |

---

## 5. 修订

| 日期 | 变更 |
|------|------|
| 2026-09-30 | KeyGen 初稿 |
| 2026-09-30 | 扩 Sign：γ 双叉 · τ/β/ω/ĉ/σ；现行 CT→SIGN |
| 2026-09-30 | 扩 Verify：UseHint/‖z‖∞；现行 CT→VERIFY |
