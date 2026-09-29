# F204 ML-DSA-87 · Verify_internal 单核优化 · SIM 实验矩阵

**日期**：2026-09-29  
**探针**：`ascendc-tests/probe-f204-aiv-ntt-verify-device/`  
**CT**：`T-MLDSA-87-VERIFY`  
**口径**：各候选算子优化均在 **SIM e2e** 试过，再选综合最优默认路径  

---

## 1. 候选全集

| ID | 方法 | 先验 | 本波 |
|----|------|------|------|
| E0 | 全标量 | — | SIM **5477495** |
| E1 | Gather NTT/INTT | — | SIM **5156544** **ADOPT** |
| E2 | +INTT 出口 Caddq+UseHint fuse | Sign Wire V2 | SIM **5061929** **ADOPT（默认）** |
| E3 | PointwiseMont V2-B | arith-vec 0.85× | e2e **5527864** **REJECT** |
| E4 | PointwiseMont V2-A | arith-vec 0.76× | e2e **5937990** **REJECT** |
| E5 | PackW1 向量嵌 | 微探针 1.88× | e2e **5183805** **REJECT** |
| E6 | ChkNorm 向量嵌 | 微探针 13.6× | e2e **5116388** **REJECT** |
| E7 | ExpandA 预计算常驻 GM | 结构不省 SHAKE | e2e **6109336** **REJECT** |
| E8 | combo | — | = E2（无新 ADOPT） |

**不试**：SHAKE 向量 · SampleInBall 向量 · MakeHint · 独立 RoundTrip · 双 AIV/满核。

开关：`VERIFY_EXP=baseline|pw_v2b|pw_v2a|pack_w1|chknorm|expanda_pre|combo`。

---

## 2. SIM 结果（相对 E2=5061929）

| ID | SIM accept tick | Δ vs E2 | 判决 |
|----|-----------------|---------|------|
| E0 scalar | 5477495 | +8.21% | 基线 |
| E1 Gather | 5156544 | +1.87% | ADOPT→被 E2 取代 |
| E2 fuse | **5061929** | — | **综合最优默认** |
| E3 pw_v2b | 5527864 | **+9.20%** | **REJECT** |
| E4 pw_v2a | 5937990 | **+17.31%** | **REJECT** |
| E5 pack_w1 | 5183805 | **+2.41%** | **REJECT**（微探针≠e2e） |
| E6 chknorm | 5116388 | **+1.08%** | **REJECT**（微探针≠e2e） |
| E7 expanda_pre | 6109336 | **+20.69%** | **REJECT** |
| E8 combo | =E2 | — | 无新因子可并 |

证据：`/opt/cursor/artifacts/verify-e-{pw_v2b,pw_v2a,pack_w1,chknorm,expanda_pre}-sim.log` · `verify-sim-matrix-results.txt` · E2=`verify-v3b-sim-accept.log`。

---

## 3. 综合最优默认路径

```text
VERIFY_NTT=aiv
VERIFY_EXP=baseline
≡ Gather NTT/INTT + InttPreReduce32CaddqUseHint
+ ExpandA on-the-fly + 标量点积 + 标量 ChkNorm + 标量 PackW1
```

更新：2026-09-29（E3–E7 SIM 齐）。
