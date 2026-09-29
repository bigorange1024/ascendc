# F204 ML-DSA · arith-vec 知识库（与推理图同步）

**配套**：[`rg-mldsa87-sign-internal.yaml`](../rg-mldsa87-sign-internal.yaml) · [`F204-ML-DSA-向量与标量改造实验计划.md`](F204-ML-DSA-向量与标量改造实验计划.md)  
**探针**：`ascendc-tests/probe-f204-aiv-ntt-arith-vec/`  
**能力**：`C-DSA-ARITH-VEC`（`C-DSA-MOD-Q` 的 AscendC 向量 MicroFill）  
**更新**：2026-09-29（Wire V2 Sign INTT-exit fuse；**NPU 复测门禁**）

---

## 0. 工具链硬门禁

- **积累/出图**：只许 `thirdparty/reasoning-graph-skill`（本机已解压）。  
- **联用**：`thirdparty/cannbot-skills`（已 clone）。  
- **禁止**：自造 Cytoscape/okf、拓扑 fallback「凑合绿」。  
- 战役 RG：`docs/rg-mldsa87-sign-internal.yaml` · 底座：`docs/specs/capability-graph/rg-capability-base.yaml`（含 `D-DSA-ARITH-WIRE-V1`）。  
- **SIM ≠ NPU 结案**：本波 ADOPT/REJECT 与整包 tick **以 SIM_DIRECT 为主**。历史上趋势常与实机同向，但 **上板前必须对 KeyGen/Sign（及改动的微探针）再跑 `-r npu` ACVP+计时**；未复测不得把 SIM tick 写成 NPU 性能结论，也不得借此催升 Γ。

---

## 1. 图谱定调（现行）

| 节点 | 含义 |
|------|------|
| `F-S4-INTT-DONE` | Gather NTT/INTT 已嵌 KeyGen/Sign；本波 **冻结** |
| `F-POINTWISE-SCALAR` | 点积仍标量 = bring-up 残留 / V2 REJECT |
| `F-KEM-VEC-LESSONS` | 类 A 可向量；类 B/SHA3 勿默认；basemul 必须微探针 |
| `D-ADOPT-V1` / `D-REJECT-V2B` / `D-REJECT-V2A` | ADOPT Reduce32/Caddq；REJECT pointwise；Wire V1 |
| `D-ADOPT-W45` | 微探针 ADOPT Decompose/Hint/ChkNorm/PackW1 |
| `D-REJECT-ROUNDTRIP` / `D-ADOPT-WIRE-V2-SIGN` | 独立 Poly* RoundTrip REJECT；Sign INTT 出口融合 ADOPT |
| `D-REJECT-KEYGEN-P2R-FUSE` | KeyGen 出口融 Power2Round 整包回退 |
| 底座 `D-DSA-ARITH-WIRE-V1` | 能力闭包图定调（经 skill 校验出图） |
| `F-AND-INT32-BLOCKED` | AscendC `And`/`Xor`/`Or`/`Not` **仅 int16/uint16** |

**不**把 Certify-prep / 升 Γ 当本波队首；优化闭环优先于催证。

---

## 2. 从 F203 抄来的硬规则（已写入计划）

1. **能跑 ≠ 该合并**：KEM basemul 向量正确但曾慢 40–60%。  
2. **无 int64 矢量** ⇒ DSA `a*b`（~46 bit）禁止截断 `Mul(int32)` 冒充 mont。  
3. **SHAKE/Keccak**：本波不向量化（对齐 KEM「勿过度向量化 SHA3」）。  
4. **bit-pack**：η/t0/z/w1 先标量；可选 E4 对照，预期不采纳。  
5. **微探针 ADOPT ≠ e2e**：独立 SetValue→vec→GetValue RoundTrip 可让整包变慢；胜出路径是 **INTT 出口 UB 驻留融合**。

---

## 3. 实验状态板（随 STATUS 刷新）

| Wave | 内容 | 状态 | 判决 |
|------|------|------|------|
| W0 | 计划 + INDEX + RG 定调 | **done** | — |
| W1 | Reduce32 / Caddq A/B | **done** | **ADOPT vec**（≈27–28× SIM） |
| W2 | PointwiseMont（先 V2-B 再 V2-A） | **done** | **REJECT V2-B**；**REJECT V2-A** |
| W3 | 胜者嵌 KeyGen/Sign | **done**（仅 V1） | KeyGen −5.6%；Sign −1.1% |
| W4–W5 | Decompose / Hint / ChkNorm / pack_w1 | **done** | 微探针 **ADOPT** |
| **Wire V2** | Sign INTT-exit fuse；禁 RoundTrip | **done** | Sign **6550017**（≈−1.3% vs V1）；KeyGen P2R fuse **REJECT** |

证据表：`ascendc-tests/probe-f204-aiv-ntt-arith-vec/STATUS.md` · Sign/KeyGen `STATUS.md`。

### W1 / W4–W5 数字（2026-09-29 · SIM_DIRECT · REPEATS=64）

| OP | scalar tick | vector tick | 比 |
|----|-------------|-------------|-----|
| Reduce32 | 365761 | 13303 | ≈27.5× |
| Caddq | 332908 | 11828 | ≈28.1× |
| Pointwise V2-B | 490279 | 573324 | **0.85×（更慢）** |
| Pointwise V2-A hybrid | 490279 | 642024 | **0.76×（更慢）** |
| Decompose | 425898 | 30093 | ≈14.2× **ADOPT** |
| MakeHint | 616268 | 430716 | ≈1.43× **ADOPT** |
| ChkNorm | 516368 | 37879 | ≈13.6× **ADOPT** |
| PackW1 | 689736 | 366629 | ≈1.88× **ADOPT** |

### Wire 整包（SIM_DIRECT）

| 配置 | KeyGen tick | Sign tick | 注 |
|------|-------------|-----------|-----|
| Gather 嵌前 | 4668183 | 6710050 | |
| Wire V1（入口 Reduce32） | **4406339** | 6637690 | |
| 独立 Poly* RoundTrip | 4450949 | 7057011 | **REJECT** |
| Wire V2 Sign fuse / KeyGen 标量 P2R | **4406339**（维持） | **6550017** | Sign **ADOPT**；KeyGen P2R fuse 4478937 **REJECT** |

### NPU 上板（Ascend910B3 · lean Σ Task Duration）

| 探针 | 路径 | ACVP | ΣTD (µs) | stamp |
|------|------|------|----------|-------|
| KeyGen GM | Gather 向量（无设备标量 NTT 开关） | PASS tc0 | **2134.580** | `dsa87_scalar_vector_npu_20260929T092557Z` |
| Sign | `SIGN_NTT=aiv` Wire V2 | PASS tg12 tc166 | **3113.700** | 同上 |
| Sign | `SIGN_NTT=scalar` S3 | PASS tg12 tc166 | **3595.520** | 同上 |

Sign **scalar/aiv ≈ 1.155×**（向量更快）。早先仅向量复测 `…083344Z`：KeyGen 2136.080 / Sign_aiv 3119.080（与本次 aiv 一致量级）。

产物：`/opt/cursor/artifacts/dsa87_scalar_vector_npu_20260929T092557Z/` · KEM 满核合表：`/opt/cursor/artifacts/qa-20260929-full-npu/` · 纪要：`qa/2026-09/2026-09-29-DSA-WireV2与KEM全算子满核NPU全量.md`。

---

## 4. 实现要点（避免假绿）

- Golden = Dilithium 同款公式 × 同 `ARITH_REPEATS`。  
- Reduce32 向量：`Adds(+2^22)` → `>>23` → `a - t*q`（`q=2^23-8191` 用 ShiftLeft/Muls/Sub）。  
- Caddq 向量：复用 `single_ntt::AddModulusIfNegative`。  
- Pointwise **V2-B/V2-A** → REJECT。  
- **Decompose** 向量：`>>`/`Muls`/`Sub`；low4 与中心化禁 And。  
- **ChkNorm**：`Abs(int32)` 不可用 → `Max(a,-a)` + lane 扫界。  
- **PackW1**：nibble 用 `Add`（禁 Or）；拆偶奇仍 lane。  
- **Wire V2 Sign**：`InttPreReduce32CaddqDecompose` / `InttAddReduce32` / `InttSubFromReduce32` / `InttPostReduce32`；ChkNorm/Pack/Hint 栈标量。  
- **禁止**：截断 `Mul(int32)` 冒充 64-bit 积；自造 viz；INTT 后再独立算术 RoundTrip 当「向量化完成」。

### cannbot 联用（诚实）

| 时机 | op | 结论 |
|------|-----|------|
| V2-A 设计 | `ascendc-api-best-practices` | `And`/`Xor`/`Or`/`Not` dtype 实测仅 int16/uint16 |
| 本波 | `ascendc-sync-audit` | **未改 SoftSync/CrossCore** → 未跑；`cannbot.status=skipped_no_handshake_change` |

---

## 5. 下一步动作（Agent）

1. ~~W1–W5 / Wire V1 / Wire V2 Sign~~ done（**SIM+CPU**）。  
2. ~~回写 KB + RG + CT；stage-gate~~ done。  
3. ~~NPU 上板 KeyGen + Sign **标量+向量**~~ done（2026-09-29 · `dsa87_scalar_vector_npu_20260929T092557Z`：KeyGen **2134.580** / Sign_aiv **3113.700** / Sign_scalar **3595.520** µs · scalar/aiv≈1.155×）。  
4. 用户确认后：升 Γ / 产品交付 checklist（非本波自动升）。  
5. 点积仍开题：需 int64 乘法向量路径或算法改写；当前无收益继续标量。  
6. 非目标：假 Mul / 擅自用 SIM tick 冒充 NPU。  
7. KEM Encaps/Decaps **cube** multi-inst 仍缺探针（本批满核 aiv-only for Encaps/Decaps）。

---

## 6. 非目标

Verify_internal · 设备 SHA3 向量 · 真 UB+Gather 合 pipe · 擅自升 Γ / push。
