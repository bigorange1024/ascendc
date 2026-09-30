# 工作样例：ML-DSA AscendC（跨域 · formal-method）

## 本样例在示范什么

**Skill 验收标准 = 能对用户提出的算子需求兜底收口**，不是「默认打完 KeyGen+Sign+Verify 一整套」。

| 原则 | 含义 |
|------|------|
| **命题定 \(T\)** | 规模、边界、验收条由**当次用户需求**决定（单 Host 探针 / 单 Device 算子 / 多算子套件均可） |
| **越大越难** | \(T\) 越大 → \(\mathrm{Dep}^*\) 越长、轮次越多；流程形状不变 |
| **Skill 保证** | 能 Narrow → 交 CT → 有界补缺 → 证据（含 REJECT）→ 到可验收停点（`Stop` / 等用户升 \(\Gamma\)） |
| **Skill 不保证** | 未经用户命题就默认做全集；一次 stable 全矩阵；擅自升 \(\Gamma\) |

历史 id `T-MLDSA-V0` 是早期「大壳」示意；实战已收成更小的现行 CT（如 `T-MLDSA-87-KEYGEN`、`T-MLDSA-87-SIGN`）。**以用户当次命题 + 现行 CT 为准**，勿把本页三算子表当成每次必做清单。

**多参数组（44/65）**：另见 [`docs/notes/F204-ML-DSA-多参数组-aiv-ntt-工作模式.md`](../../../docs/notes/F204-ML-DSA-多参数组-aiv-ntt-工作模式.md)。队列第 1 刀现行 CT=`T-MLDSA-44-KEYGEN`；**必须**先参数影响分析再 Probe；禁 87 硬套。

---

## 目标 \(T\)（由用户命题填，下表仅示例）

先把用户原话写成可判定的 \(T\)（示例三档，**只做用户点到的档**）：

| 档 | 示例命题 | 示例 CT id | 停点（示意） |
|----|----------|------------|--------------|
| 小 | 「只要 q=8380417 模约简 Host 探针」 | `T-MLDSA-…-MOD-Q` | 该探针 CPU(+约定 SIM) 绿 → `Stop` |
| 中 | 「ML-DSA-87 Sign_internal 设备路径」 | `T-MLDSA-87-SIGN` | Sign_internal CPU+SIM（+用户要求的 NPU）对拍绿；Verify **不在** \(T\) → `Stop` |
| 大 | 「incubating 单参数组 KeyGen+Sign+Verify」 | `T-MLDSA-V0` 或拆成三张 CT | 用户点名的算子均绿；可拆多张 CT 串行，勿无 CT 开写 |

公共约束（不论档位，除非用户明示放宽）：

1. 真参数 / 禁零垫；不引用 Forbidden 模板；跨核握手遵守 eng-anti-hang \(\Gamma\)。  
2. CT 全程领先源码；积木以 candidate+`tests_ok` 推进（`gamma_policy=retrospective` 时可延后升 \(\Gamma\)）。  
3. **不**默认要求：全参数矩阵、NPU 性能最优、一次交付 stable、未点名的兄弟算子。

---

## 可挂靠的已有 \(\Gamma\)（方法论 / 工程 · 非算法等价）

从 `docs/specs/capability-graph/graph.yaml` **复用引用**（示例类，以现行 certified 为准）：

- eng-anti-hang / verify / eng-perf 口径 / tool-cursor-skill / SHAKE·Keccak **设备哈希方法论**  
- **不可**把 `C-MOD-Q-BARRETT-VEC`（\(q=3329\)）或 Ops12 kem-op 当作 DSA 算术已覆盖  

---

## Missing 波次菜单（示意 · 按 \(T\) 裁剪，不是必做全表）

> 下列 ID 为 **建议命名**；真正进入 \(\mathrm{Dep}^*\) 前须经 **formal-method** 写成 candidate 节点。  
> **只把用户 \(T\) 真正依赖的波次写入 CT `missing`**；未点名的算子波次不进本轮 \(\mathrm{Dep}^*\)。

| 波次 | 建议能力 | 为何不能跳过（当 \(T\) 依赖它时） |
|------|----------|----------------------------------|
| D0 | schema/参数卡（ML-DSA-44/65/87 真参数，禁零垫） | Forbidden / 真参数 |
| D1 | \(q=8380417\) 模运算 + Dilithium NTT 契约 | ≠ ML-KEM NTT |
| D2 | 采样（含拒采样相关）/ 哈希域分离 | ≠ CBD η=2 |
| D3 | 打包 / hint / high-low bits 编解码 | KEM codec 不覆盖 |
| D4 | KeyGen 算子探针 | 仅当 \(T\) 含 KeyGen |
| D5 | Sign / Sign_internal 算子探针 | 仅当 \(T\) 含 Sign |
| D6 | Verify 算子探针 | 仅当 \(T\) 含 Verify |
| D7 | 多算子 glue + incubating 目录与 customspec | 仅当 \(T\) 明确要拼套件 |

`MinimalFill`：对**本轮 CT 的 missing 队首**逐项打；每轮只打队首。用户扩大命题 → 另开/改写 \(T\)（或新 CT），**不**在无授权下把 D6/D7 塞进已 `Stop` 的 Sign CT。

---

## 开局 CT 草稿动作

1. **复述用户命题** → 写成 \(T\)（含明确「不在范围内」）。规模不清先问清再入库。  
2. formal-method（工作流 A）：只登记本 \(T\) 需要的 candidate（及 deps 边）。  
3. 写/改现行 CT（如 `T-MLDSA-87-SIGN.yaml`）：`permit=DENIED`，`missing=` 本轮裁剪后的队。  
4. Probe 队首 + Forbidden 对照；证伪也入库（ADOPT/REJECT）。  
5. 直至本 \(T\) 关键路径 \(M=\emptyset\)（或用户改命题 / Narrow）。  
6. 若用户要写 `examples/`：GRANTED 后 `$写方案$` → customspec → 【预研】写码。  
7. 扩大范围（加 Verify、扩参数组、NPU 性能卡）：**新命题 / 新 CT 或显式改 \(T\)**，禁止无 CT 改架构。

---

## 明确禁止

- 把本页 D0–D7 当成「每次必须打完的固定流水线」。  
- 用户只要 Sign_internal 时顺手开写 Verify / 宣称「DSA 三算子已齐」。  
- 抄 `examples/stable/ml-kem/**` 改参数当 DSA。  
- Host 侧冒充签名哈希主路径。  
- 无 CT 声称「ML-DSA 可以开始写了」。  
- CT 已 `next_action: Stop` 仍继续扩 scope 或催升 \(\Gamma\)（除非用户新命题）。  
