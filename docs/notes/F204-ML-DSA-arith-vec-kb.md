# F204 ML-DSA · arith-vec 知识库（与推理图同步）

**配套**：[`rg-mldsa87-sign-internal.yaml`](../rg-mldsa87-sign-internal.yaml) · [`F204-ML-DSA-向量与标量改造实验计划.md`](F204-ML-DSA-向量与标量改造实验计划.md)  
**探针**：`ascendc-tests/probe-f204-aiv-ntt-arith-vec/`  
**能力**：`C-DSA-ARITH-VEC`（`C-DSA-MOD-Q` 的 AscendC 向量 MicroFill）  
**更新**：2026-09-29

---

## 0. 工具链硬门禁

- **积累/出图**：只许 `thirdparty/reasoning-graph-skill`（本机已解压）。  
- **联用**：`thirdparty/cannbot-skills`（已 clone）。  
- **禁止**：自造 Cytoscape/okf、拓扑 fallback「凑合绿」。  
- 战役 RG：`docs/rg-mldsa87-sign-internal.yaml` · 底座：`docs/specs/capability-graph/rg-capability-base.yaml`（含 `D-DSA-ARITH-WIRE-V1`）。

---

## 1. 图谱定调（现行）

| 节点 | 含义 |
|------|------|
| `F-S4-INTT-DONE` | Gather NTT/INTT 已嵌 KeyGen/Sign；本波 **冻结** |
| `F-POINTWISE-SCALAR` | 点积/Reduce32/Caddq 仍标量 = bring-up 残留 |
| `F-KEM-VEC-LESSONS` | 类 A 可向量；类 B/SHA3 勿默认；basemul 必须微探针 |
| `D-ADOPT-V1` / `D-REJECT-V2B` | ADOPT Reduce32/Caddq；REJECT pointwise V2-B；Wire V1 |
| 底座 `D-DSA-ARITH-WIRE-V1` | 能力闭包图定调（经 skill 校验出图） |

**不**把 Certify-prep / 升 Γ 当本波队首；优化闭环优先于催证。

---

## 2. 从 F203 抄来的硬规则（已写入计划）

1. **能跑 ≠ 该合并**：KEM basemul 向量正确但曾慢 40–60%。  
2. **无 int64 矢量** ⇒ DSA `a*b`（~46 bit）禁止截断 `Mul(int32)` 冒充 mont。  
3. **SHAKE/Keccak**：本波不向量化（对齐 KEM「勿过度向量化 SHA3」）。  
4. **bit-pack**：η/t0/z/w1 先标量；可选 E4 对照，预期不采纳。

---

## 3. 实验状态板（随 STATUS 刷新）

| Wave | 内容 | 状态 | 判决 |
|------|------|------|------|
| W0 | 计划 + INDEX + RG 定调 | **done** | — |
| W1 | Reduce32 / Caddq A/B | **done** | **ADOPT vec**（≈27–28× SIM） |
| W2 | PointwiseMont（先 V2-B 再 V2-A） | **V2-B done** | **REJECT V2-B**（慢 17%）；V2-A 另开 |
| W3 | 胜者嵌 KeyGen/Sign | **in progress**（仅 V1） | ACVP 字节一致 |
| W4–W5 | Decompose / pack 可选 | pending | — |

证据表：`ascendc-tests/probe-f204-aiv-ntt-arith-vec/STATUS.md`。

### W1 数字（2026-09-29 · SIM_DIRECT · REPEATS=64）

| OP | scalar tick | vector tick | 比 |
|----|-------------|-------------|-----|
| Reduce32 | 365761 | 13303 | ≈27.5× |
| Caddq | 332908 | 11828 | ≈28.1× |
| Pointwise V2-B | 490279 | 573324 | **0.85×（更慢）** |

---

## 4. 实现要点（避免假绿）

- Golden = Dilithium 同款公式 × 同 `ARITH_REPEATS`。  
- Reduce32 向量：`Adds(+2^22)` → `>>23` → `a - t*q`（`q=2^23-8191` 用 ShiftLeft/Muls/Sub）。  
- Caddq 向量：复用 `single_ntt::AddModulusIfNegative`。  
- Pointwise **V2-B**：标量 `MontgomeryReduce(int64)` + 向量 `Reduce32`（过渡）。  
- Pointwise **V2-A**：3-limb schoolbook（对齐 `MlDsaFold23`）；未完成前勿嵌整包。

---

## 5. 下一步动作（Agent）

1. CPU 四格：`reduce32|caddq` × `scalar|vector` 0-diff。  
2. `SIM_DIRECT=1` 同输入填 STATUS tick 表 → adopt/reject。  
3. 回写本 KB §3 + RG changelog + CT `notes`；`rg_viz` 出图。  
4. 验收 subagent 按计划 §4 门禁打 Verdict。

---

## 6. 非目标

Verify_internal · 设备 SHA3 向量 · 真 UB+Gather 合 pipe · 擅自升 Γ / push。
