# F204 ML-DSA · Sign_internal 边界与业界实践

**日期**：2026-09-28  
**状态**：定稿知识（决策已拍：NPU = `Sign_internal`）  
**关联**：参数卡 [`docs/specs/fips204-mldsa87-parameter-card.md`](../specs/fips204-mldsa87-parameter-card.md) · CT `T-MLDSA-87-SIGN` · 实现方案 [`F204-ML-DSA-87-Sign_internal-aiv-ntt实现方案.md`](F204-ML-DSA-87-Sign_internal-aiv-ntt实现方案.md)

---

## 1. FIPS 204 分层（必须对齐的契约）

| 层 | 算法 | 入参 | 谁做 |
|----|------|------|------|
| 外层 | Alg.2 `ML-DSA.Sign(sk, M, ctx)` | 变长 `M` + `ctx≤255` | **Host** |
| 内层 | Alg.7 `ML-DSA.Sign_internal(sk, M', rnd)` | 定长语义的 `M'` + 32B `rnd` | **NPU**（本工程） |
| 可选更内 | external-μ / `Sign_core(μ)` | 64B `μ` + `rnd` | 可选第二档（本波不做） |

Alg.2 实质只有两步：

1. 校验 `|ctx|≤255`；采 `rnd←RBG`（hedged）或 `rnd←0³²`（deterministic）。  
2. `M' ← 0x00 ‖ |ctx| ‖ ctx ‖ M`，再调用 `Sign_internal(sk, M', rnd)`。

`Sign_internal` 才是算力主体：`μ←H(tr‖M')` → `ρ''←H(K‖rnd‖μ)` → **rejection 循环**（ExpandMask / Âŷ / HighBits / SampleInBall / 范数与 hint 检查）→ `sigEncode`。

Verify 同构：Host 做 Alg.3 拼 `M'`；NPU 做 Alg.8 `Verify_internal`（本 CT **不做** Verify，另开）。

---

## 2. 业界怎么切这条边界

| 来源 | 做法 | 对 NPU 的启示 |
|------|------|----------------|
| **cuPQC** | Device `Sign(message, len, sk, entropy)`；无 `ctx` API；Host `get_entropy` | CUDA 上变长 absorb 便宜 → 可吞 message；**AI Core 不宜照搬** |
| **GPU 论文**（cuML-DSA 2023/1522、HT-GPU-Dilithium 2024/1365 等） | 多 Round-3：`μ=H(tr‖M)`；Host 调度/batch，Device 跑 rejection | 几乎**不谈** FIPS `ctx→M'`；优化点在 rejection/NTT |
| **NIST FAQ 2025-03** | 明确允许 **external μ**；Module A 算 μ，Module B 跑 internal | 加速器切内层 = 标准认可 |
| **OpenSSL** | `ml_dsa_sign_internal(mu,…)`；`msg_is_mu`；`EVP_MD-ML-DSA-MU` | 软件库也把 μ 与 rejection 拆开 |
| **Luna HSM** | `CKM_EXTMU_ML_DSA`：HSM 只吃 64B μ | 与「变长消息不进密码模块」同动机 |
| **itzmeanjan/ml-dsa** | 三层：`sign` / `sign_internal(M')` / `sign_core(μ)` | API 分层最清晰 |
| **liboqs** | 对外 `sign_with_ctx_str`；另有 `sign_extmu` | 默认外层；加速器用 ext-μ/internal |

**结论（已拍板）**：本工程 NPU 契约 = **`Sign_internal(sk, M', rnd)`**。  
Alg.2（`ctx`/`M`/`rnd` 采集）留 Host。不跟 cuPQC 把变长 message 塞进 AI Core。

与 KEM 对齐：stable 层是 `*_internal`；「是否包 RNG」= 是否做非 internal（见 [`F203-ML-KEM-external-vs-internal与liboqs随机性.md`](F203-ML-KEM-external-vs-internal与liboqs随机性.md) §5）。

---

## 3. `Sign_internal` 计算骨架（ML-DSA-87）

参数：`(k,ℓ)=(8,7)`，`η=2`，`τ=60`，`β=120`，`γ₁=2¹⁹`，`γ₂=(q-1)/32`，`ω=75`，`λ/4=CTILDEBYTES=64`。  
期望 rejection 轮数 ≈ **3.85**（FIPS Table；Cat-5）。

```text
skDecode → (ρ, K, tr, s1, s2, t0)
Â ← ExpandA(ρ)                         # NTT 域 k×ℓ
μ ← H(tr ‖ M', 64)
ρ'' ← H(K ‖ rnd ‖ μ, 64)
κ ← 0
loop:
  y ← ExpandMask(ρ'', κ)               # ℓ polys ∈ [-γ₁+1, γ₁]
  w ← INTT(Â ◦ NTT(y))
  w1 ← HighBits(w)
  c̃ ← H(μ ‖ w1Encode(w1), 64)
  c ← SampleInBall(c̃);  ĉ ← NTT(c)
  z ← y + INTT(ĉ ◦ NTT(s1))
  r0 ← LowBits(w − INTT(ĉ ◦ NTT(s2)))
  if ‖z‖∞≥γ₁−β or ‖r0‖∞≥γ₂−β: κ+=ℓ; continue
  h ← MakeHint(…); check ‖c·t0‖∞ / ω
  if fail: κ+=ℓ; continue
  return sigEncode(c̃, z, h)
```

I/O 量级（字节）：`sk=4896`，`sig=4627`，`rnd=32`，`M'` 变长但 Host 已定；`μ/ρ''/c̃` 各 64B。

---

## 4. 与已有 KeyGen 能力的关系

| 已有（KeyGen 实验） | Sign 复用方式 |
|--------------------|---------------|
| `C-DSA-MOD-Q` / `C-DSA-AIV-NTT` | 直接复用 |
| `C-DSA-PACK-KEY` | `skDecode` |
| `C-SHAKE-XOF` / Keccak | μ、ρ''、c̃、Expand*、SampleInBall |
| `C-DSA-SAMPLE-KEYGEN`（ExpandS） | **不**直接用于 Sign；Sign 要 ExpandMask / SampleInBall |
| 设备标量 KeyGen | ExpandA + NTT 内积经验可抄；Sign 多 rejection 与 rounding |

**新开缺项**（须入库 candidate，见能力图谱）：ExpandA（显式）、ExpandMask、SampleInBall、Rounding/Hint、PackSig、顶层 `C-DSA87-SIGN-INTERNAL`。

---

## 5. 禁令与诚实边界

- **禁**把 Alg.2 / 变长 `ctx` 拼接入 AIV 主路径（边界不清且 UB/流式 absorb 成本差）。  
- **禁**用 ML-KEM `q=3329` / Tag5T NTT 冒充 DSA。  
- **禁** Host 冒充设备 SHAKE 主路径当「设备已证」。  
- **本波不做**：HashML-DSA、external-μ 设备档、Verify、cube-ntt、满卡多实例 Sign。  
- **rejection 上界**：FIPS 允许限制循环次数（Sign_internal ≤814 次）；实现须有明确失败语义，禁静默假绿。
