# T-stable-on-950：适配改什么 · RegTensor 能否「快速改造」

**日期**：2026-11-05（2026-11-07 链至平台优化 KB）  
**跟踪**：[`qa/TODO.md`](../../qa/TODO.md) · **T-stable-on-950**  
**结论先看**：**上 950 跑通**与 **用 RegTensor 提速**是两件不同量级的事；后者**不能**指望对 stable 做机械替换式快改。  
**优化推理库**：950 单核下一刀见 [`kb-pqc-opt-950PR.md`](kb-pqc-opt-950PR.md)；910 可继承底座见 [`kb-pqc-opt-910B3.md`](kb-pqc-opt-910B3.md)。

---

## 0. 现状对照

| 树 | 编程模型 | 工具链默认 | 950 真机 |
|----|----------|------------|----------|
| `examples/stable`（自研 Ops12） | `LocalTensor` / `DataCopy` / MIX `KERNEL_TYPE_MIX_AIC_1_2` / Tag5T Cube NTT | CANN 9.0 系 · `SOC=Ascend910B*` | **未跑** |
| `ascend950-tests`（批处理提取） | `RegTensor` + `__simd_vf__` / `__simd_callee__`（`__NPU_ARCH__==3510`）· independent_batch | CANN **9.1** · `Ascend950PR_*` | **已绿** |

stable 内 **零处** `RegTensor` / `AscendC::Reg`（已全树检索）。ML-KEM stable 设备侧量级约 **数万行** C++，cube 路径深度依赖 UB 融合 + CrossCore。

---

## 1. 「上 950 跑起来」要改什么（适配，非 RegTensor）

目标：自研算子在 **950PR + CANN 9.1** 上**编过、正确性过**；性能先用现有口径另表记录。

### 1.1 建议阶段

| 阶段 | 内容 | 预期改动量 | 风险 |
|------|------|------------|------|
| **A. 工具链/SOC** | `source scripts/ascend950/use-cann91.sh`；`run.sh -r npu -v Ascend950PR_*`（精确 SOC 名以机上 `npu-smi`/toolkit 为准）；CMake/`ASCEND_CANN_PACKAGE_PATH` 指 9.1 | 脚本/构建为主 | API 弃用、头路径、链接 |
| **B. API/同步冒烟** | 先 **aiv-ntt 单算子**（无 Cube），再 **cube MIX** | 中：SoftSync/CrossCore/UB 对齐在 950 上可能行为差 | MIX 挂死、静默错 |
| **C. Ops12 正确性矩阵** | 512/768/1024 × 六算子 × 两路线（或先缩 cube+Decrypt-aiv） | 修编译/对拍问题 | 参数组×路线组合多 |
| **D. 950 性能另表** | 单实例时延或满核；**禁止**写入 910 by-route；**禁止**与批处理 `ops/s` 混表 | 测量脚本 | 口径混淆 |

### 1.2 适配时优先碰的点（清单）

1. **CANN 9.1**：stable 今日默认绑 9.0 布局；须旁路 `~/Ascend91`，勿污染 910 验收。  
2. **SOC_VERSION**：全部 `Ascend910B4` 默认要可覆盖为 950PR 变体。  
3. **MIX / Cube**：`KERNEL_TYPE_MIX_AIC_1_2`、Stage 握手、`SyncAll` 在 950 核数（约 28 AIC / 56 AIV）下的语义与满核 `blockDim` 上限。  
4. **仿真**：950 **不以** 910 SIM 绿当作 950 验收；真机 NPU 为准。  
5. **隔离**：适配产物可平行目录或 `SOC` 开关，**不要**把批处理树源码 merge 进 stable，也**不要**宣称「批处理已绿 = stable 已上 950」。

### 1.3 什么叫「最小适配成功」

- 至少 1 个 KEM 算子（建议 Encaps-768 cube 或 aiv）在 950PR：**编译 + 对拍 PASS**。  
- 再扩到约定矩阵；性能数字进独立纪要。

---

## 2. RegTensor：能否「快速改造已有代码」提速？

### 2.1 短答

**不能快速、不能机械替换。**  
把 `LocalTensor` 循环改成 `RegTensor` 不是换类型名，而是换一套 **VF / 寄存器 SIMD 编程模型**（`__simd_vf__`、Gather/LoadAlign、mask、与 UB 的边界）。

### 2.2 为何快改不成立

| 点 | stable 现状 | RegTensor 热路径（950 批处理） |
|----|-------------|--------------------------------|
| NTT | Tag5T：**AIV 编码 → Cube MMAD → AIV merge** | 多为 **AIV 寄存器蝶形**（另有 LocalTensor NTT 变体）；与 Cube 三段式**不是同一算法映射** |
| 数据平面 | UB 长驻留 + 融合契约 | 寄存器通道为主，按请求/tile 进出 GM |
| 并行 | 单实例 MIX 或满核每核一份算子 | independent_batch：一次 API 多请求 |
| 代码门闸 | 无 | 批处理核大量 `#if __NPU_ARCH__ == 3510` |

因此：

- **Cube/Tag5T 主路径**：不存在「加点 RegTensor 就更快」的补丁；RegTensor 吃的是 **AIV 向量寄存器**，不是替换 Cube MMAD。  
- **局部 AIV 核**（basemul、CBD 后处理、ByteEncode、Keccak 段）：理论上可**逐步**用 VF 重写积木，但是**新实现 + 对拍**，工作量按积木计周，不是按文件 sed。  
- **对齐批处理峰值**：还要 batch 编排 / Host API 窗；只改单实例 stable **到不了** suite-all 那种 `ops/s` 叙事。

### 2.3 可行路线（若要提速）

| 路线 | 做法 | 速度 | 性能期望 |
|------|------|------|----------|
| **R0 先上 950** | 仅适配，不改算法映射 | 相对快 | 验证可运行；性能未必优于 910 画像 |
| **R1 积木级 VF** | 从 SampleNTT/Keccak 或 basemul 抽 1～2 个核做 RegTensor 旁路，`#if 3510` | 中 | 局部加速；端到端看主导段 |
| **R2 双后端** | stable 编排保留；热路径可链到已验证的 950 VF 积木（**接口适配**，非拷贝整树） | 大 | 有望接近批处理设备核，仍差在 batch Host |
| **R3 以批处理为 950 产品路径** | 自研语义对拍批处理；stable 继续服务 910 | 产品策略 | 950 吞吐继续吃批处理树 |

**推荐默认**：**R0 →（可选）R1**；不要在 R0 未绿前并行开大规模 RegTensor 重写。R3 可作为产品分流（文档已分章）。

### 2.4 明确不建议

- 「全仓 LocalTensor → RegTensor」自动迁移。  
- 为追 RegTensor 拆掉已验证的 UB 融合 / MIX 握手却不重建相位。  
- 把批处理 `ops/s` 填进 stable/910 表，或把 stable ΣTD 与批处理混比冒充「改造收益」。

---

## 3. 对 T-stable-on-950 的执行建议

1. **本周可交付叙事**：R0 冒烟（单算子 950 绿）+ 本文评估（适配 vs RegTensor 边界）。  
2. **RegTensor**：单独立项（例如 T-stable-950-regtensor-pilot），绑定具体积木与前后对比口径。  
3. **文档**：F203 文可续写一小节「自研上 950 的适配层 vs 批处理 RegTensor 层」——等 R0 有数据再写，避免空谈。

### 3.1 落地树（2026-11-05 · 未推送）

工作区已建 [`ascend950-tests/probe-stable-ops-950/`](../../ascend950-tests/probe-stable-ops-950/)：stable KEM Ops12 + DSA aiv/cube 迁入；默认 `Ascend950PR_9599`；矩阵 **FAIL-FAST**。  
本地 CANN 9.1 已能 **configure+build** Encaps-768 aiv（及尝试 cube）；**真机正确性待用户开 950PR**。策略：一错即停，禁止整表傻等。

---

## 4. 证据锚点

- stable 无 RegTensor：`rg RegTensor examples/stable/ml-kem` → 空。  
- 950 VF 门闸：`ascend950-tests/.../mlkem_ntt_vf.hpp` 等 `__NPU_ARCH__ == 3510`。  
- 隔离纪律：[`ascend950-tests/INDEX.md`](../../ascend950-tests/INDEX.md)。  
- 批处理已绿 ≠ stable 已上 950：[`qa/2026-11/2026-11-05-登记自有实现上950.md`](../../qa/2026-11/2026-11-05-登记自有实现上950.md)。
