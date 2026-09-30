# FIPS 204 ML-DSA-65 参数卡（实验开局 · 未锁生产）

**状态**：**实验草案**（2026-09-30）  
**现行 CT**：无（[`T-MLDSA-65-VERIFY`](closure-tables/T-MLDSA-65-VERIFY.yaml) 已 **Stop**）  
**已收束**：[`T-MLDSA-65-KEYGEN.yaml`](closure-tables/T-MLDSA-65-KEYGEN.yaml) · [`T-MLDSA-65-SIGN.yaml`](closure-tables/T-MLDSA-65-SIGN.yaml) · [`T-MLDSA-65-VERIFY.yaml`](closure-tables/T-MLDSA-65-VERIFY.yaml)  
**下一刀**：`T-MLDSA-44-SIGN` Expand  
**工作模式**：[`docs/notes/F204-ML-DSA-多参数组-aiv-ntt-工作模式.md`](../notes/F204-ML-DSA-多参数组-aiv-ntt-工作模式.md)  
**禁令**：禁零垫；禁 87/44 硬套；未 GRANTED 禁 `examples/`

---

## 0. 本卡服务的 \(T\)

| 项 | 值 |
|----|-----|
| 参数组 | **仅 ML-DSA-65** |
| 现行算子 | **无**（KeyGen/Sign/Verify 均 Stop） |
| 路线 | aiv-ntt |
| 不在范围 | 44；Alg.3 上核；ExpandMask |

---

## 1. 真参数（FIPS 204 Table 2）

| 符号 | 值 | KeyGen | Sign | Verify |
|------|-----|--------|------|--------|
| \(q,n,d\) | 8380417 / 256 / 13 | ✓ | ✓ | ✓ |
| \((k,\ell)\) | **(6, 5)** | ✓ | ✓ | ✓ |
| \(\eta\) | **4** | ✓ | skDecode | — |
| \(\tau\) | **49** | — | ✓ | SampleInBall |
| \(\beta\) | **196** | — | ✓ | \(\|z\|_\infty\) 界 |
| \(\gamma_1\) | **\(2^{19}\)** | — | ✓ | ✓（**同 87**） |
| \(\gamma_2\) | **\((q-1)/32\)** | — | ✓ | UseHint（**同 87**） |
| \(\omega\) | **55** | — | ✓ | hint |
| \(\|\tilde{c}\|\) | **48** | — | ✓ | ✓ |

### 尺寸

| 项 | 字节 |
|----|------|
| pk / sk | **1952** / **4032** |
| `POLYZ` / `POLYW1` | 640 / 128（γ₁=2¹⁹ · γ₂=/32） |
| `POLYH` | \(\omega+k=61\) |
| **σ** | **3309** = \(48+5\cdot640+61\) |

---

## 2. Sign I/O（设备 · 已 Stop）

| 项 | 规格 |
|----|------|
| 输入 | `sk[4032]`，`M'[mlen]`，`rnd[32]`，`mlen` |
| 输出 | `sig[3309]` |
| Launch | 1-launch · AIV_ONLY · blockDim=1（Probe） |

Host：Alg.2 拼 \(M'\) + 供 `rnd`（见 `C-DSA-SIGN-BOUNDARY`）。

---

## 3. Verify I/O（设备 · 已 Stop）

| 项 | 规格 |
|----|------|
| 输入 | `pk[1952]`，`M'[mlen]`，`sig[3309]`，`mlen` |
| 输出 | accept / reject（设备侧约定见探针） |
| Launch | 1-launch · AIV_ONLY · blockDim=1（Probe） |

Host：Alg.3 拼 \(M'\)（见 `C-DSA-VERIFY-BOUNDARY`）；本 T **不**把 ctx 拼接入 AIV。

---

## 4. 修订

| 日期 | 变更 |
|------|------|
| 2026-09-30 | KeyGen 初稿 |
| 2026-09-30 | 扩 Sign：τ/β/γ/ω/ĉ/σ；CT→SIGN |
| 2026-09-30 | 扩 Verify I/O；CT→VERIFY |
| 2026-09-30 | Verify Host+Device 收束；CT→Stop；下一刀 44-Sign |
