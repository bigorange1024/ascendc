# 2026-11-30 · PQC→FHE：格密码工程能力与 Skills 抽象草案

**状态**：讨论稿（**未**改 `.cursor/skills/`；实施须用户当次确认）  
**背景**：Ascend950 开发重心将从 PQC 转向 FHE；需把现有格密码相关工程知识与 Agent 能力抽成可迁移包，服务新项目。  
**原则**：抽的是 **平台/流程/数学工程不变量**，不是把 ML-KEM/ML-DSA 探针日记搬过去。

---

## 1. 目标

| 目标 | 说明 |
|------|------|
| **可带到 FHE 仓** | 新项目冷启动时，Agent 知道「先契约、再单核、再并行、再对照硬件」 |
| **可检查** | 门禁仍在：customspec / 口径分表 / 真机铁律；不靠口头经验 |
| **可裁剪** | PQC 专用选型（如「DSA 主看 AIV」）降为可选 domain 包，不污染 FHE 默认路径 |
| **与开源线正交** | cann/crypto 开源流程另项；本项管「怎么做格密码 NPU 工程」 |

---

## 2. 现有资产地图（本仓）

### 2.1 Skills（操作面）

| Skill | 可迁移性 | 备注 |
|-------|----------|------|
| `ascendc-engineering-notes` | **高** | UB/GM/同步/DataCopy 等平台通则；FHE 内核同样需要 |
| `ascendc-impl-spec` / `pre-research` / `ascendc-delivery` | **高** | 写方案→预研→交付目录纪律；与算法族无关 |
| `formal-method` + RG / cannbot | **中高** | 闭包/缺项/一算子一刀；FHE 换 domain 图即可 |
| `vendor/*`（env / npu-smi / profiling） | **高** | 平台运维 |
| PQC 硬钉子（AGENTS 里 DSA 选型、Ops12 口径） | **低→外置** | 应迁到 `domain/pqc-*` 包，勿默认加载进 FHE |

### 2.2 知识库 / 技术总结（内容面）

| 类 | 代表 | FHE 相关性 |
|----|------|------------|
| NTT / 模算术 / 驻留融合 | F203/F204 优化方法；NTT 契约；UB 融合总结 | **高**（多项式环、NTT、基乘是 FHE 核心） |
| 910 vs 950 分叉 | stable-port vs batch；ΣTD vs ops/s | **高**（FHE 也会有单次延迟 vs 吞吐） |
| ExpandA / 哈希墙 | DSA 选型钉 | **中**（FHE 也可能有大矩阵展开/采样） |
| Cube vs AIV 选型方法论 | 「计入真实墙后再选型」 | **高**（方法可迁；结论数字不可抄） |
| 拒采满墙 | DSA 专用 | **低**（除非 FHE 方案含拒绝采样） |
| 真机/SIM/Cloud 纪律 | AGENTS、CANNLab、HiDevLab | **高** |

### 2.3 工程模式（可写成「模式卡」）

1. **Internal 边界**：变长/Host 拼装 vs 设备定长热路径  
2. **1-launch 全链 → 再分片/满核**  
3. **口径三表**：lean ΣTD / 分片 T_pipe / batch ops/s，禁混表  
4. **对照路线必须含真实瓶颈段**（如设备 ExpandA）  
5. **分树**：stable / shard / cube / batch 目录隔离  
6. **参数组是变体不是新栈**（44/65/87 教训 → FHE 多参数同理）  
7. **适配 ≠ 单核代差**（950 port  parity）

---

## 3. 建议拆包结构（讨论）

```text
.cursor/skills/
  lattice-npu-core/          # 新建：格密码 NPU 工程核心（PQC+FHE 共用）
  ascendc-engineering-notes/ # 保持：平台通则
  ascendc-impl-spec|pre-research|delivery/  # 保持
  formal-method/             # 保持；domain 图外置
  domain-pqc/                # 可选：F203/F204 选型与口径钉子（默认 FHE 不加载）
  domain-fhe/                # 新建：FHE 参数/噪声预算/自举等 domain 钉子（后填）

docs/notes/kb-lattice-npu/   # 人读：从现有 notes 提炼的模式卡（非探针日记）
docs/specs/opt-knowledge/    # 已有 910/950 KB：抽「平台分叉」章进 lattice 核心
```

**第一刀不做**：立刻大改现有 Skill 正文；先交模式卡目录 + 迁移清单，**你确认后再改 SKILL.md**。

---

## 4. 迁移清单（候选写入 `lattice-npu-core`）

| ID | 能力一句话 | 主要来源 | FHE 用法 |
|----|------------|----------|----------|
| L-PIPE-1LAUNCH | 单次密钥/同态算子优先 1-launch 收束 | F203 O1 / F204 O1 | 自举/NTT 流水少同步 |
| L-NTT-VEC | Gather/寄存器向量蝶形按 ISA 分面 | F203 O2 / 950 VF | CKKS/BFV NTT |
| L-RESIDE | 同域衔接，中间量留更快存储 | F203 O3 | 多层 NTT 减 GM |
| L-SAMPLE-DEV | 大对象由设备展开，禁 Host 假快 | F204 O4 ExpandA | 密钥/多项式采样 |
| L-METRIC-SPLIT | ΣTD / T_pipe / ops/s 分表 | 910+950 KB | 单次 vs 批推理 |
| L-ROUTE-HONEST | 对照路线计入真实墙再选型 | Cube+ExpandA | Cube vs Vector 选型 |
| L-PORT-NO-JUMP | SoC 适配不承诺单核代差 | K-950-PORT-* | 950 FHE port |
| L-TREE-SPLIT | stable/shard/cube/batch 分树 | examples + 950 forks | FHE 仓目录 |
| L-PARAM-VARIANT | 多安全级=参数变体 | 44/65/87 工作模式 | 多多项式度数/模数 |

---

## 5. 与 FHE 新项目的接口假设（待你改）

| 假设 | 默认 | 需确认 |
|------|------|--------|
| 仍用 AscendC + 950PR | 是 | 是否同时保 910 |
| 仍分 stable / batch | 是 | FHE 产品形态是否偏批推理 |
| 形式方法 / RG 是否默认开 | 跨域任务开 | FHE 冷启动是否强制 CT |
| 开源是否走 cann/crypto | 另项 | FHE 是否同 SIG 或新仓 |

---

## 6. 建议下一刀（仍不改 Skill 文件）

1. 从 F203/F204 PDF + `kb-pqc-opt-910B3/950PR` 抽出 **10 张模式卡**（每卡：问题 / 做法 / 禁忌 / 验收口径）。  
2. 列「PQC-only」钉子清单，准备迁出 AGENTS 默认区。  
3. 草拟 `lattice-npu-core/SKILL.md` 大纲（触发词、加载顺序、禁加载 domain-pqc）——**等你确认再落盘**。  
4. FHE domain：只留空壳目录与「噪声预算/模数链」占位，等内容来自新项目。

---

## 7. 非目标

- 不把本仓 PQC 源码树整包改名当 FHE  
- 不在未确认时改 `.cursor/skills/**`  
- 不替代 cann/crypto 开源摸底（见同日另一篇）
