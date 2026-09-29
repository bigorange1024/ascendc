# STATUS — probe-f204-aiv-ntt-arith-vec

| 项 | 值 |
|----|-----|
| 计划 | [`F204-ML-DSA-向量与标量改造实验计划.md`](../../docs/notes/F204-ML-DSA-向量与标量改造实验计划.md) W1/W2 |
| 能力 | `C-DSA-ARITH-VEC`（MicroFill） |
| Golden | Dilithium `reduce32` / `caddq` / `montgomery_reduce`∘`reduce32` · 同 `ARITH_REPEATS=64` |
| 图谱 | `D-ADOPT-V1` / `D-REJECT-V2B`；viz `docs/rg-mldsa87-sign-internal.viz.html` |

## CPU（Ascend910B4 · tikicpulib）

| `ARITH_OP` | `ARITH_IMPL` | 正确性 |
|------------|--------------|--------|
| reduce32 | scalar | **PASS** |
| reduce32 | vector | **PASS** |
| caddq | scalar | **PASS** |
| caddq | vector | **PASS** |
| pointwise | scalar | **PASS** |
| pointwise | vector (V2-B) | **PASS** |
| pointwise | vector (V2-A hybrid) | **PASS** |

## SIM A/B（Ascend910B4 · SIM_DIRECT · REPEATS=64 · seed=1）

| `ARITH_OP` | `ARITH_IMPL` | Total tick | 正确性 | 判决 |
|------------|--------------|------------|--------|------|
| reduce32 | scalar | **365761** | PASS | — |
| reduce32 | vector | **13303** | PASS | **ADOPT**（≈27.5×） |
| caddq | scalar | **332908** | PASS | — |
| caddq | vector | **11828** | PASS | **ADOPT**（≈28.1×） |
| pointwise | scalar | **490279** | PASS | 基线 |
| pointwise | vector (V2-B) | **573324** | PASS | **REJECT**（慢 ≈17%） |
| pointwise | vector (V2-A hybrid) | **642024** | PASS | **REJECT**（慢 ≈31%） |

**说明**：标量路径对齐 KeyGen/Sign（栈 poly + GM 逐字）；向量路径 DataCopy + VU。  
V2-B = 标量 `MontgomeryReduce(int64)`（LocalTensor Get/Set）+ 向量 Reduce32 → **不嵌**。  
V2-A hybrid = 2-limb `B=2^11` 向量 `Mul` schoolbook + lane `int64` mont（**禁** int32 `And`/`Xor`/`Or`/`Not`，DAV_C220 仅 int16）→ 正确但更慢，**不嵌**。

```bash
ARITH_OP=reduce32 ARITH_IMPL=scalar SIM_DIRECT=1 bash run.sh -r sim -v Ascend910B4
ARITH_OP=reduce32 ARITH_IMPL=vector SIM_DIRECT=1 bash run.sh -r sim -v Ascend910B4
ARITH_OP=pointwise ARITH_IMPL=vector SIM_DIRECT=1 bash run.sh -r sim -v Ascend910B4
```

## Acceptance 旁注（2026-09-29）

- 报告：[`docs/notes/F204-ML-DSA-向量与标量改造-验收报告.md`](../../docs/notes/F204-ML-DSA-向量与标量改造-验收报告.md) → **PASS_WITH_NITS**（W1）；V2-B/V2-A 后追加 REJECT
- W1 ADOPT；W2 V2-B/V2-A **REJECT**；Wire **仅 V1**；点积保持标量

更新：2026-09-29
