# FIPS 204 ML-DSA-65 参数卡（实验开局 · 未锁生产）

**状态**：**实验草案**（2026-09-30）  
**现行 CT**：[`docs/specs/closure-tables/T-MLDSA-65-KEYGEN.yaml`](closure-tables/T-MLDSA-65-KEYGEN.yaml)  
**工作模式**：[`docs/notes/F204-ML-DSA-多参数组-aiv-ntt-工作模式.md`](../notes/F204-ML-DSA-多参数组-aiv-ntt-工作模式.md)  
**禁令**：禁零垫；禁 87/44 硬套；KeyGen 不实现 γ₁/γ₂ Sign 积木

---

## 0. 本卡 \(T\)

| 项 | 值 |
|----|-----|
| 参数组 | **仅 ML-DSA-65** |
| 算子 | **仅** KeyGen_internal |
| 路线 | aiv-ntt |
| 不在范围 | Sign/Verify；44；examples Write |

---

## 1. 公共 / 专用

| 符号 | 值 | KeyGen？ |
|------|-----|----------|
| \(q,n,d\) | 8380417 / 256 / 13 | 是 |
| \((k,\ell)\) | **(6, 5)** | 是 |
| \(\eta\) | **4** | 是（≠44/87 的 η=2） |
| \(\tau,\beta,\gamma_1,\gamma_2,\omega,\tilde{c}\) | 49 / 196 / \(2^{19}\) / \((q-1)/32\) / 55 / 48B | **否** |

### 尺寸（KeyGen）

| 项 | 字节 |
|----|------|
| `POLYETA_PACKEDBYTES` | **128**（η=4） |
| `POLYT1` / `POLYT0` | 320 / 416 |
| **pk** | **1952** = \(32+6\cdot320\) |
| **sk** | **4032** = \(64+64+5\cdot128+6\cdot128+6\cdot416\) |

---

## 2. I/O

ξ(32) → pk(1952) / sk(4032)；ACVP ML-DSA-65 KeyGen。

## 3. 修订

| 日期 | 变更 |
|------|------|
| 2026-09-30 | Expand 初稿 |
