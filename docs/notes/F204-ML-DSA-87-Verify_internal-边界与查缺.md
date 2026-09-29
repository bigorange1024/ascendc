# F204 ML-DSA · Verify_internal 边界与能力查缺

**日期**：2026-09-29  
**状态**：开局定稿（用户命题：实现验签 · 单核尽量调优 · **不**升 incubating/stable）  
**CT**：`T-MLDSA-87-VERIFY` · route=`aiv-ntt` · `gamma_policy=retrospective`

---

## 1. 用户命题（本波 \(T\)）

| 项 | 内容 |
|----|------|
| **做** | FIPS 204 **Alg.8 `Verify_internal`**（ML-DSA-87）；Host 孪生 → Device 单 AIV；正确性优先，单核尽量调优 |
| **不做** | Alg.3 外层（ctx→M'）进 AIV；incubating/`examples`；stable；升 Γ；满核多实例；cube 主路径 |
| **停点** | Host ACVP/liboqs 对拍绿 + Device CPU+SIM 绿（NPU 另门禁）；CT → `Stop` |

与 Sign 同构切分：

| 层 | 算法 | 谁做 |
|----|------|------|
| 外层 | Alg.3 `ML-DSA.Verify(pk, M, ctx, σ)` | **Host**（拼 `M'` / pre） |
| 内层 | Alg.8 `Verify_internal(pk, M', σ)` | **NPU**（本 T） |

---

## 2. Alg.8 计算骨架（对齐 pqcrystals / liboqs ref）

```text
if |σ|≠CRYPTO_BYTES: reject
(ρ, t1) ← pkDecode(pk)
(c̃, z, h) ← sigDecode(σ)          # 非法 hint 布局 → reject
if ‖z‖∞ ≥ γ₁−β: reject
tr ← H(pk, 64)                      # TRBYTES
μ  ← H(tr ‖ M', 64)                 # 本工程：prelen=0，M' 已由 Host 备好
c  ← SampleInBall(c̃);  ĉ ← NTT(c)
Â  ← ExpandA(ρ)
w  ← INTT( Â◦NTT(z) − ĉ◦NTT(t1·2^d) )
w1 ← UseHint(h, w)
c̃' ← H(μ ‖ w1Encode(w1), CTILDEBYTES)
accept iff c̃ = c̃'
```

**相对 Sign**：无 rejection 环、无 ExpandMask、无 sk；热路径是 **一次** 矩阵点积 + INTT + UseHint + 挑战重哈希。

---

## 3. 能力查缺（相对现行图谱）

| id | 角色 | Verify 需要？ | 现状 |
|----|------|---------------|------|
| `C-DSA87-PARAM-CARD` | 参数 | 是 | tests_ok · ∉Γ |
| `C-DSA-MOD-Q` | 约简 | 是 | tests_ok · ∉Γ |
| `C-DSA-NTT` / `C-DSA-AIV-NTT` / `C-DSA-AIV-INTT` | NTT/INTT | 是 | tests_ok · ∉Γ；可嵌 |
| `C-DSA-EXPAND-A` | Â | 是 | tests_ok |
| `C-DSA-SAMPLE-IN-BALL` | c←c̃ | 是 | tests_ok |
| `C-DSA-ROUNDING` | **UseHint**（Verify 特有热路径） | 是 | Host 已含 UseHint；Device 向量仍开题 |
| `C-DSA-PACK-KEY` | pkDecode | 是 | tests_ok |
| `C-DSA-PACK-SIG` | sigDecode / w1Encode | 是 | tests_ok |
| `C-SHAKE-XOF` | H / ExpandA | 是 | ∈Γ（方法论） |
| `C-DSA-EXPAND-MASK` | y 采样 | **否** | Sign-only |
| `C-DSA87-SIGN-INTERNAL` / KeyGen | 对拍产 σ/pk | 对照用 | Stop；本 T 不重做 |
| **`C-DSA-VERIFY-BOUNDARY`** | Alg.3 vs Alg.8 | **缺 → 本波入库** | candidate |
| **`C-DSA87-VERIFY-INTERNAL`** | 顶层算子 | **缺 → 本波入库** | candidate · tests_ok=false |

**真缺口（须新开探针/代码）**

1. **顶层 `Verify_internal` Host 孪生**（vendor wrap 或自研对齐 ACVP）  
2. **Device 单 AIV 全链**（1-launch；启动时 pk/σ/M' 齐）  
3. **单核调优菜单**（正确性后）：复用 Sign Wire 的 Gather NTT/INTT；Â on-the-fly vs 常驻；点积暂标量（与 Sign 同 REJECT 结论）；UseHint 先标量  

**非缺口（勿重复造）**：ExpandA / SampleInBall / PackSig unpack / Rounding UseHint Host / aiv-ntt 原语。

---

## 4. 单核调优原则（本波）

1. **正确性锁死优先**：Host 字节级对拍 → Device CPU → SIM →（另门）NPU。  
2. **一核一完整 Verify 实例**（`blockDim=1` bring-up；满核另 T）。  
3. 优先复用 Sign Device 已 ADOPT 的 Gather fwd/INTT 与 **INTT 出口融合**（Verify：Caddq+UseHint）；**不**为 Verify 重开点积向量战役。  
4. 禁止：假绿（忽略 hint 非法）、Host 冒充设备 SHAKE、SIM tick 冒充 NPU µs、升 incubating/stable。

---

## 5. 分阶（CT `next`）

| 阶 | 内容 | 验收 |
|----|------|------|
| V0 | 边界+Dep* 入库（本文 + CT + graph） | CT `Expand`→`Probe` |
| V1 | Host `Verify_internal` vs ACVP/liboqs | `probe-f204-aiv-ntt-verify-host` PASS |
| V2 | Device 标量/已有 NTT 嵌 1-launch | CPU+SIM PASS |
| V3 | Gather NTT/INTT；ExpandA 评估 | tick **5156544** ADOPT |
| V3b | INTT 出口 UseHint fuse | tick **5061929** ADOPT |
| V3c | SIM 全因子矩阵 E3–E7 + combo | pw/pack/chknorm/ExpandA **全 REJECT**；最优=E2 |
| V4 | （可选）NPU 实机 | 用户另行授权 |

现行焦点：**V3c 已收束 · CT `Stop`**（SIM 全矩阵齐；综合最优 = E2 fuse 5061929；E3–E7 REJECT）。NPU=V4 另授。
