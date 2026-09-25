# F204 ML-DSA Z_q 算术探针设计（C-DSA-MOD-Q）

**日期**：2026-09-25  
**Skill**：`formal-method` · CT `T-MLDSA-87-KEYGEN` · `next_action=Probe` 队首  
**状态**：Host 标量证据波；设备向量 MicroFill 另开

---

## 1. 为何不能复用 `f203_mod_q`

| | FIPS 203 / Kyber | FIPS 204 / ML-DSA |
|--|------------------|-------------------|
| q | 3329 | **8380417** |
| 共享库 | `library/shared/f203_mod_q/` | **`library/shared/f204_mod_q/`** |
| 典型约简 | Barrett μ=314, k=20 | **reduce32 + Montgomery（QINV）** |
| Forbidden | — | 禁把 Ops12 / Tag5T 当 DSA 模板 |

结论：新开 `f204_mod_q`，禁止改参抄 Kyber Barrett。

---

## 2. 本轮 Probe 交付物

| 路径 | 角色 |
|------|------|
| `library/shared/f204_mod_q/mod_q_params.hpp` | q / QINV / reduce32 / μ₄₆ 常数 |
| `library/shared/f204_mod_q/mod_q_host.hpp` | Host 可引用标量 API |
| `ascendc-tests/probe-f204-mod-q-host/` | Python golden + C++ host 对拍 |
| 本笔记 | 契约与后续缺口 |

API：`montgomery_reduce` · `reduce32` · `caddq` · `freeze` · `fqmul` · `mod_add` / `mod_sub` · `mod_q_i64`（golden）。

---

## 3. 不变量（验收）

1. `q * QINV ≡ 1 (mod 2^{32})`。  
2. 对 Dilithium 声称上界内的 `a`：`freeze(a) ∈ [0,q)` 且 `freeze(a) ≡ a (mod q)`。  
3. `freeze(montgomery_reduce(a)) ≡ a · 2^{-32} (mod q)`（|a| 取探针安全区）。  
4. `fqmul(a,b) ≡ a·b·2^{-32} (mod q)`，`a,b ∈ [0,q)`。  

**非目标（本轮）**：AscendC `LocalTensor` 向量 Barrett；NTT 蝶形；与 liboqs 整包 KeyGen 对拍。

---

## 4. 后续 MinimalFill（仍 DENIED 写 examples）

1. 用户确认 `C-DSA87-PARAM-CARD` → Γ（若尚未）。  
2. 用户确认 `C-DSA-MOD-Q` → Γ（Host 证据齐后）。  
3. 可选 MicroFill：设备向量约简（μ₄₆=8396807 或 Mont 向量化）→ 仍挂同一 id 或拆子节点（入库时定）。  
4. 下一积木 Probe：`C-DSA-NTT`（依赖已获证或至少 tests_ok 的 MOD-Q）。

---

## 5. 与 CT 关系

- `PermitCode` 在 Missing 非空时保持 **DENIED**。  
- 本探针路径 ∈ `fill_whitelist`（`library/shared/`、`ascendc-tests/`）。  
- **禁止**因本探针绿就写 `examples/**/ml-dsa*`。
