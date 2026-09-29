# STATUS — probe-f204-aiv-ntt-arith-vec

| 项 | 值 |
|----|-----|
| 计划 | [`F204-ML-DSA-向量与标量改造实验计划.md`](../../docs/notes/F204-ML-DSA-向量与标量改造实验计划.md) W1–W5 |
| 能力 | `C-DSA-ARITH-VEC`（MicroFill） |
| Golden | Dilithium 同款公式 · `ARITH_REPEATS=64` · seed=1 |
| 图谱 | `docs/rg-mldsa87-sign-internal.yaml` · viz `docs/rg-mldsa87-sign-internal.viz.html` |

## CPU（Ascend910B4 · tikicpulib）

| `ARITH_OP` | `ARITH_IMPL` | 正确性 |
|------------|--------------|--------|
| reduce32 | scalar\|vector | **PASS** |
| caddq | scalar\|vector | **PASS** |
| pointwise | scalar\|V2-B\|V2-A | **PASS** |
| decompose | scalar\|vector | **PASS**（含 a0） |
| makehint | scalar\|vector | **PASS** |
| chknorm | scalar\|vector | **PASS** |
| pack_w1 | scalar\|vector | **PASS** |

## SIM A/B（Ascend910B4 · SIM_DIRECT · REPEATS=64 · seed=1）

| `ARITH_OP` | scalar tick | vector tick | 比 | 判决 |
|------------|-------------|-------------|-----|------|
| reduce32 | 365761 | **13303** | ≈27.5× | **ADOPT**（已 Wire V1） |
| caddq | 332908 | **11828** | ≈28.1× | **ADOPT**（微探针；热路径未嵌） |
| pointwise V2-B | 490279 | 573324 | 0.85× | **REJECT** |
| pointwise V2-A | 490279 | 642024 | 0.76× | **REJECT** |
| **decompose** | 425898 | **30093** | ≈14.2× | **ADOPT**（未嵌 Sign） |
| **makehint** | 616268 | **430716** | ≈1.43× | **ADOPT**（未嵌；lane hint） |
| **chknorm** | 516368 | **37879** | ≈13.6× | **ADOPT**（Max\|a\|+lane；未嵌） |
| **pack_w1** | 689736 | **366629** | ≈1.88× | **ADOPT**（nibble Add；未嵌） |

**说明**
- V2-A：2-limb Mul + lane mont；禁 int32 And/Xor。  
- Decompose：low4/中心化用 Shift/Sub/Muls（禁 And）。  
- ChkNorm：`Abs` **无 int32** → `Max(a,-a)`。  
- PackW1：0..15 时 `Add`≡`Or`；even/odd 仍 lane 拆。  
- W4/W5 **ADOPT = 微探针胜出**；整包：**独立 RoundTrip REJECT**；**Sign Wire V2 INTT-exit fuse ADOPT**（6550017）。

```bash
ARITH_OP=decompose ARITH_IMPL=vector SIM_DIRECT=1 bash run.sh -r sim -v Ascend910B4
ARITH_OP=pack_w1 ARITH_IMPL=scalar SIM_DIRECT=1 bash run.sh -r sim -v Ascend910B4
```

更新：2026-09-29
