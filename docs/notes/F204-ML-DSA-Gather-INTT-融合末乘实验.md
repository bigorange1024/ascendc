# F204 ML-DSA Gather-INTT：融合末乘实验

**日期**：2026-09-28  
**探针**：`ascendc-tests/probe-f204-aiv-ntt-intt-gather/`  
**能力候选**：`C-DSA-AIV-INTT`（新原语探针；**不**声称 Sign S4 全完成）

---

## 1. 目标

经典 Dilithium `invntt_tomont`（q=8380417，n=256）在 Gentleman–Sande 蝶形后另有：

```text
for j in 0..255:  a[j] = mont_reduce(f * a[j])   # f = 41978 = mont²/256
```

本实验把 **f 融进最后一层根表 / 蝶形**，使 Gather 风格 AIV INTT **无独立 N-pass**。

---

## 2. 融合公式（Montgomery 正确）

设末层 `len=128`，一对 `(t,u)=(a[j],a[j+len])`，`zeta = -zetas[k]`（与 pqcrystals 相同）：

| 经典 | 融合 |
|------|------|
| `a[j]=t+u`；事后 `mont(f·a[j])` | `a[j]=mont(f·(t+u))` |
| `a[j+len]=mont(zeta·(t−u))`；事后再 `mont(f··)` | `a[j+len]=mont((f⊙zeta)·(t−u))`，`f⊙zeta=mont(f·zeta)` |

Host 证明：`scripts/prove_fuse_scale.py` — 64 组随机，**caddq 后 ≡ classic**（少数 ±q 代表差来自 mont 复合，可接受）。

---

## 3. Gather 布局

正向 author（`probe-f204-aiv-ntt-author`）8 个绝对布局 `L0..L7` 对应 CT `len=128→1`。  
INTT 取 **逆序** `L7..L0`（GS `len=1→128`），相对 Gather 由布局差生成（字节偏移，与正向同构）。  
**结论**：无需从零再生一张「数学上不同」的置换族；正向表取逆即可。

末层根：3-limb 打包 `f⊙zeta`（高半）+ 独立 `kInttScaleF`（低半乘 f）。核内 **禁止** 硬编码 `41978` 或 `for j<256 mont(f*a[j])`。

---

## 4. 设备路径

- 复用 author `modular.hpp` / `MlDsaFold23`（拷入探针）。
- 蝶形：GS；末层 `ButterflyFused`。
- Golden：Dilithium `invntt_tomont` ∘ `caddq`。
- A/B：`INTT_IMPL=scalar|gather`（同探针 · 同 golden）。

| `INTT_IMPL` | SIM Total tick | wall | 备注 |
|-------------|----------------|------|------|
| **scalar**（Dilithium + 末 N-pass） | **74373** | 11.9 s | 对照基线 |
| **gather**（融末乘） | **16129** | 2.6 s | ≈**4.61×** vs scalar |
| Host 表仿真 | — | — | PASS |
| CPU gather | — | — | PASS |

---

## 5. 与 Sign 的关系

- Sign Device S4 仍可继续用标量 INTT；本探针是 **可替换原语**。
- **不**把本探针标成 Sign 全链完成；CT warn 仅提示「Gather-INTT 探针已存在」。

---

## 6. 残留缺口

- 尚未嵌进 `probe-f204-aiv-ntt-sign-device` 同 launch。
- 点积 / 其它 Sign 热路径仍标量。
- `C-DSA-NTT` 契约层尚未把 INTT 证据并入 deps（可选后续）。
