# F204 ML-DSA KeyGen 采样探针设计（C-DSA-SAMPLE-KEYGEN · aiv-ntt）

**日期**：2026-09-25  
**Skill**：`formal-method` · CT `T-MLDSA-87-KEYGEN` · `route=aiv-ntt`  
**状态**：Host ExpandS 证据波；设备采样 / ExpandA 另开

---

## 1. 契约（ML-DSA-87）

| 项 | 值 |
|----|-----|
| η | **2** |
| (k, ℓ) | **(8, 7)** |
| ρ' 长度 | CRHBYTES=**64** |
| s1 | `poly_uniform_eta(ρ', nonce=0..ℓ-1)` |
| s2 | `poly_uniform_eta(ρ', nonce=ℓ..ℓ+k-1)` |
| XOF | SHAKE256(seed ‖ nonce_le16)，rate=136 |
| rej | η=2：半字节 `<15` → `t↦t-(205t>>10)*5` → 系数 `2-t` ∈ [-2,2] |

对齐：liboqs / pqcrystals `mldsa-87_ref` `poly_uniform_eta` / `rej_eta`。  
**非本波**：ExpandA（SHAKE128 矩阵）、SampleInBall、设备 XOF 主路径。

---

## 2. 交付物（本波）

| 路径 | 角色 |
|------|------|
| `library/shared/f204_sample_keygen/` | Host ExpandS API |
| `ascendc-tests/probe-f204-aiv-ntt-sample-keygen/` | Python hashlib golden + C++/tiny_sha3 对拍 |
| 本笔记 | 契约 |

探针目录名含 **`aiv-ntt`**：锁定本 T 实验路线（采样本身为 Host；后续 KeyGen 编排挂 `C-DSA-AIV-NTT`）。

---

## 3. 验收

1. 系数均 ∈ [-2,2]。  
2. 固定 ρ' 下 Host C++ 与 Python `hashlib.shake_256` **逐系数**一致（含续挤块）。  
3. `bash ascendc-tests/probe-f204-aiv-ntt-sample-keygen/run.sh` → ALL PASS。

---

## 4. 与 CT

- `permit` 仍 **DENIED**（尚缺 PACK / KEYGEN）。  
- `gamma_policy=retrospective`：本波只标 `tests_ok`，**不**催升 Γ。  
- 下一队首：`C-DSA-PACK-KEY`。
