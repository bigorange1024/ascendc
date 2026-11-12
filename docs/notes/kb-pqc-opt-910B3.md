# PQC 优化实现知识库 · Ascend910B3

> **读者**：要在 910B3 上继续挖 PQC 单核/满核，或为 950 对照「可继承底座」的人与 Agent。  
> **机读**：[`docs/specs/opt-knowledge/kb-pqc-opt-910B3.yaml`](../specs/opt-knowledge/kb-pqc-opt-910B3.yaml)  
> **算子图**：[`docs/specs/reasoning-graphs/INDEX.md`](../specs/reasoning-graphs/INDEX.md)（`*-910`）  
> **工程前提（非加速日记）**：[`ascendc-engineering-kb.md`](ascendc-engineering-kb.md) · [`docs/rg-ascendc-engineering.yaml`](../rg-ascendc-engineering.yaml)

---

## 0. 怎么用 · 准入

| 你要做的事 | 先读 |
|------------|------|
| 理解「图谱里大量底层能力」从哪来 | §1 L0 |
| 开新优化刀（同平台） | §1 → §2 → 对应算子 RG |
| 判断某条旧笔记是否有用 | §0.1 准入；无用则别并进推理 |
| 给 950 当对照前提 | 整份 L0/L1 作为 `K-950-INHERIT-*` 的上游 |

### 0.1 准入 / 拒收

**准入（优化知识）**：能改变「写哪条热路径 / 选哪条路线 / 用什么口径验收」的已验证断言。  
**拒收（无用知识）**：战役刀号、挂死排错流水、假绿阶梯全文、SIM session 病案——除非已凝成**直接约束优化形态**的硬禁（见 §1.3）。

旧 KB 用法：

| 旧资产 | 并入方式 |
|--------|----------|
| `Encrypt-cann-ntt-kb` / `Encrypt-aiv-vector-kb` | 只取路线不变量与 1-launch 契约 |
| `F203-*` 技术总结 | 微内核/UB 证据 |
| `F204-arith-vec-kb` | DSA 向量化 ADOPT/REJECT |
| `ascendc-engineering-kb` | **只取**短 CrossCore 禁令 + ΣTD 口径 |
| hang / cannbot-rebuild 战役 KB | **不**并入主链 |

---

## 1. L0 · 已验证底层优化能力

算子 RG（如 Encaps-910）上看到的大量节点，正是这些**前期已挖过的底座**——不是缺优化，而是优化已沉淀为可挂靠能力。

### 1.1 度量契约

| ID | 断言 |
|----|------|
| `K-910-METRIC-SIGMATD` | 1-launch 主口径 = **ΣTD** |
| `K-910-METRIC-TPIPE` | 分片/图路径主口径 = **T_pipe**；禁与 ΣTD 混比 |

### 1.2 路线 · 变换 · 融合

| ID | 断言 | 深文 |
|----|------|------|
| `K-910-DUAL-ROUTE` | cube-ntt ↔ aiv-ntt 双路线 | Encrypt 双 KB |
| `K-910-TAG5T` | Tag5T/2s1e；S1–S3 禁 Gather | `MLKEM-NTT-*` |
| `K-910-UB-RESIDE` | NTT↔内积 UB 驻留 | `F203-2s1e-*` · 行18–19 |
| `K-910-1LAUNCH` | 设备全链少 launch；禁 Host 中间态 | cann-ntt KB L7–L9 |
| `K-910-FUSE-NEEDS-SYNC` | 融合收益以短 CrossCore 为前提 | MIX 反卡死 · engineering RG |

### 1.3 同步硬禁（优化前提）

| ID | 断言 |
|----|------|
| `K-910-SHORT-CC` | 短 CrossCore；禁 SoftSync / flag 5·7 / Wait∋SyncAll |

### 1.4 微内核 · 哈希 · 满核

| ID | 断言 |
|----|------|
| `K-910-MK-SAMPLE-CBD-ENC` | SampleNTT / CBD η2 / ByteEncode₁₂ / Compress |
| `K-910-HASH-INLINE` | ProcessInline + PermuteFast；**≠** 自动 e2e 跃迁 |
| `K-910-MULTI-INST` | 每核一实例；AIV≤40 / Cube≤20 |

### 1.5 平台栈闭包

**`K-910-STACK`**：双路线 + Tag5T/UB + 微内核 + 短同步 + 1-launch + 满核实例模型。  
→ 950 `stable-port` **原样继承此栈**，不会因为换 SoC 自动变快。

---

## 2. L2 · 算子应用规则（怎么挂底座）

| ID | 规则 |
|----|------|
| `K-910-OP-ROUTE-PICK` | Decrypt 常偏 aiv；Encaps/KeyGen 常偏 cube |
| `K-910-OP-ENCAPS-VIA-ENCRYPT` | aiv Encaps 优化挂 Encrypt 变换段 |
| `K-910-OP-KEYGEN-PREP` | KeyGen 先 prep 微内核，compute 驻留 NTT 域 |
| `K-910-OP-DSA` | bat16 + 满墙拒采；shard→T_pipe；Cube SV **设备 ExpandA** |
| `K-910-OP-DSA-AIV-FIRST` | **单用例主看 AIV**；shard 辅助；Cube 对照（2026-11-12） |
| `K-910-OP-SLH` | 哈希优先；多核 SHARD+图 |

细链按算子打开对应 `rg-*-910.yaml`。

---

## 3. 明确拒绝

| ID | 拒绝 |
|----|------|
| `K-910-REJECT-MATMUL-NTT` | Matmul+Gather NTT / limbsplit |
| `K-910-REJECT-WALL-AS-PERF` | Host wall 冒充算子性能 |

---

## 4. 从本 KB 出发的合法推理

1. **同平台再挖单核**：先定位主导段 ∈ {采样, 哈希, 变换, 编码, 握手等待}，再只叠 L0 微内核/驻留，禁开已 reject 路径。  
2. **对照 950**：任何「950 单核变快」声称，必须先过 `kb-pqc-opt-950PR` 的分叉公理；本 KB 只提供可继承前提。  
3. **缺条目**：先补算子 RG / 技术总结，再登记 `K-910-*`，禁止脑补能力。
