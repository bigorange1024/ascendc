# ML-DSA-65 KeyGen · 参数影响与缺项（Expand）

**CT**：`T-MLDSA-65-KEYGEN`  
**参照**：87（已交付）+ 44 KeyGen（本会话刚收束）  
**结论**：**η=4** 使 ExpandS / η-pack **算法分叉**；不可 reuse `f204_sample_keygen(_44)` / `f204_pack_key(_44)` 的 η=2 路径。

---

## 1. 对照

| 符号 | 87 | 44 | 65 | KeyGen 消费 |
|------|----|----|----|-------------|
| \((k,\ell)\) | (8,7) | (4,4) | **(6,5)** | 是 |
| \(\eta\) | 2 | 2 | **4** | 是 |
| \(q,n,d\) | 同 | 同 | 同 | 是 |
| γ₁/γ₂/τ/ω | — | — | — | **否** |
| pk/sk | 2592/4896 | 1312/2560 | **1952/4032** | 是 |

---

## 2. 能力分类

**可挂靠**：`C-DSA-MOD-Q` / `C-DSA-AIV-NTT` / `C-DSA-AIV-INTT` / SHAKE。

**须新开**（禁硬套）：

| id | 原因 |
|----|------|
| `C-DSA65-PARAM-CARD` | 新卡 |
| `C-DSA65-SAMPLE-KEYGEN` | η=4 rej 与 pack 位宽异于 η=2 |
| `C-DSA65-PACK-KEY` | POLYETA=128；布局 (6,5) |
| `C-DSA65-KEYGEN` | 顶层 Host→Device |

**禁硬套**：改 87/44 sample/pack 的 `kEta`/`kK` 冒充 65；在 87/44 设备目录改参。

---

## 3. MinimalFill

1. PARAM-CARD  
2. SAMPLE η=4@(6,5)  
3. PACK 1952/4032  
4. Host KEYGEN ACVP-65  
5. Device Gather  

---

## 4. 修订

| 日期 | 变更 |
|------|------|
| 2026-09-30 | Expand 初稿（44 Stop 后开刀） |
