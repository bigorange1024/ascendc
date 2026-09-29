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
| `D-ADOPT-V1` / `D-REJECT-V2B` / `D-REJECT-V2A` | ADOPT Reduce32/Caddq；REJECT pointwise V2-B 与 V2-A hybrid；Wire V1 |
| 底座 `D-DSA-ARITH-WIRE-V1` | 能力闭包图定调（经 skill 校验出图） |
| `F-AND-INT32-BLOCKED` | AscendC `And`/`Xor`/`Or`/`Not` **仅 int16/uint16**（cannbot API + 本波编译证伪） |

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
| W2 | PointwiseMont（先 V2-B 再 V2-A） | **done** | **REJECT V2-B**（慢 17%）；**REJECT V2-A hybrid**（慢 31%） |
| W3 | 胜者嵌 KeyGen/Sign | **done**（仅 V1） | KeyGen −5.6%；Sign −1.1%；ACVP 绿；点积标量 |
| W4–W5 | Decompose / Hint / ChkNorm / pack_w1 | **done** | 均 **ADOPT vec**（未嵌 Sign）；见 STATUS |

证据表：`ascendc-tests/probe-f204-aiv-ntt-arith-vec/STATUS.md`。

### W1 数字（2026-09-29 · SIM_DIRECT · REPEATS=64）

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

**W4/W5 注**：ADOPT 仅微探针；**未**自动嵌 Sign（需另波 ACVP）。PackW1 胜出与 F203 ByteEncode「类 B 常标量」不完全同构（本探针为 nibble Add，非宽位 Gather 拼字）。

---

## 4. 实现要点（避免假绿）

- Golden = Dilithium 同款公式 × 同 `ARITH_REPEATS`。  
- Reduce32 向量：`Adds(+2^22)` → `>>23` → `a - t*q`（`q=2^23-8191` 用 ShiftLeft/Muls/Sub）。  
- Caddq 向量：复用 `single_ntt::AddModulusIfNegative`。  
- Pointwise **V2-B**：标量 `MontgomeryReduce(int64)` + 向量 `Reduce32`（过渡）→ REJECT。  
- Pointwise **V2-A hybrid**：2-limb `B=2^11` 向量 `Mul` + lane int64 mont；**禁** int32 按位拼 carry（API 仅 int16）→ 正确但 REJECT。  
- **Decompose** 向量：`>>`/`Muls`/`Sub`；low4 与中心化禁 And。  
- **ChkNorm**：`Abs(int32)` 不可用 → `Max(a,-a)` + lane 扫界。  
- **PackW1**：nibble 用 `Add`（禁 Or）；拆偶奇仍 lane。  
- **禁止**：截断 `Mul(int32)` 冒充 64-bit 积；自造 viz 替代 `reasoning-graph-skill`。

### cannbot 联用（诚实）

| 时机 | op | 结论 |
|------|-----|------|
| V2-A 设计 | `ascendc-api-best-practices` | `And`/`Xor`/`Or`/`Not` 在 repeat 表中列出，但 **dtype 组合实测仅 int16/uint16**（CPU 编不过 int32） |
| 本波 | `ascendc-sync-audit` | **未改 SoftSync/CrossCore** → 未跑；`cannbot.status=skipped_no_handshake_change` |

---

## 5. 下一步动作（Agent）

1. ~~W1/W2/W3/W4/W5 A/B~~ done。  
2. Wire V1 已绿；W4/W5 ADOPT **可选嵌 Sign**（另开 Probe + ACVP）。  
3. 回写 KB + RG（`D-ADOPT-W45`）+ CT；`rg_validate`/`rg_viz`。  
4. 验收 subagent。  
5. 非目标：升 Γ / SHA3 向量 / 假 Mul。

---

## 6. 非目标

Verify_internal · 设备 SHA3 向量 · 真 UB+Gather 合 pipe · 擅自升 Γ / push。
