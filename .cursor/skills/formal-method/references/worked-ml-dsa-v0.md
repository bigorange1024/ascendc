# 工作样例：ML-DSA AscendC v0（incubating）

## 目标 \(T\)

- **id**：`T-MLDSA-V0`  
- **ℓ**：`incubating`  
- **一版质量还不错** 的操作定义（本 Skill 验收，非 stable）：  
  1. 单参数组（建议先 **ML-DSA-65** 或仓库选定的一组）  
  2. KeyGen / Sign / Verify 设备路径 **CPU + SIM** 对拍通过（golden 同源）  
  3. 不引用 Forbidden 模板；跨核握手遵守 eng-anti-hang \(\Gamma\)  
4. CT 全程领先源码；积木以 candidate+`tests_ok` 推进（`gamma_policy=retrospective` 时可延后升 \(\Gamma\)；成功再追溯）  
5. **不**要求：全参数矩阵、NPU 性能最优、一次交付 stable  

## 可挂靠的已有 \(\Gamma\)（方法论 / 工程 · 非算法等价）

从 `docs/specs/capability-graph/graph.yaml` **复用引用**（示例类，以现行 certified 为准）：

- eng-anti-hang / verify / eng-perf 口径 / tool-cursor-skill / SHAKE·Keccak **设备哈希方法论**  
- **不可**把 `C-MOD-Q-BARRETT-VEC`（\(q=3329\)）或 Ops12 kem-op 当作 DSA 算术已覆盖  

## 必须新开并入库的 Missing 波次（示意）

> 下列 ID 为 **建议命名**；真正进入 \(\mathrm{Dep}^*\) 前须经 **formal-method** 写成 candidate 节点。

| 波次 | 建议能力 | 为何不能跳过 |
|------|----------|--------------|
| D0 | schema/参数卡（ML-DSA-44/65/87 真参数，禁零垫） | Forbidden / 真参数 |
| D1 | \(q=8380417\) 模运算 + Dilithium NTT 契约 | ≠ ML-KEM NTT |
| D2 | 采样（含拒采样相关）/ 哈希域分离 | ≠ CBD η=2 |
| D3 | 打包 / hint / high-low bits 编解码 | KEM codec 不覆盖 |
| D4 | KeyGen 算子探针 | 顶层之一 |
| D5 | Sign 算子探针 | 通常最重 |
| D6 | Verify 算子探针 | |
| D7 | 三算子 glue + incubating 目录与 customspec | 接缝 |

`MinimalFill` 默认顺序：D0→D1→…→D7；每轮只打队首。

## 开局 CT 草稿动作

1. formal-method（工作流 A）：登记 D0–D7 candidate（及 deps 边）。  
2. 写 `docs/specs/closure-tables/T-MLDSA-V0.yaml`：`permit=DENIED`，`missing=D0…`。  
3. Probe D0 参数卡 + Forbidden 对照。  
4. 直至关键路径 \(M=\emptyset\)（或本轮显式 Narrow 为「仅 KeyGen 探针」并改写 \(T\)）。  
5. GRANTED 后 `$写方案$` → customspec → 【预研】写码。  
6. 迭代升级：另开 card（v1）扩参数组 / NPU / 优化不变量，**不**在无 CT 情况下直接改架构。

## 明确禁止

- 抄 `examples/stable/ml-kem/**` 改参数当 DSA。  
- Host 侧冒充签名哈希主路径。  
- 无 CT 声称「ML-DSA 可以开始写了」。  
