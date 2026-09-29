# docs/specs/closure-tables — 闭包表（CT）

每次「先交闭包表再写码」的机读 CT（原称 method card）。  
Skill：`.cursor/skills/formal-method/` · 说明：`docs/research/method-math-Skill写法与使用说明.md`  
**产物落点与退役**：`.cursor/skills/formal-method/references/artifact-ledger.md`  
**阶段门禁评估**：`.cursor/skills/formal-method/references/stage-gate-review.md` · 记录 [`reviews/`](reviews/INDEX.md)

| 文件 | 角色 | 处置 |
|------|------|------|
| [`T-MLDSA-87-VERIFY.yaml`](T-MLDSA-87-VERIFY.yaml) | **现行**：ML-DSA-87 `Verify_internal`（aiv-ntt · 探针） | **Probe**（队首 `C-DSA87-VERIFY-INTERNAL` · **Host 齐**；下一刀 **Device 1-launch**）；不升 incubating/stable |
| [`T-MLDSA-87-SIGN.yaml`](T-MLDSA-87-SIGN.yaml) | Sign_internal 收束 | 审计保留；`next=Stop`；勿与 VERIFY 并行当焦点 |
| [`T-MLDSA-87-KEYGEN.yaml`](T-MLDSA-87-KEYGEN.yaml) | KeyGen Host/设备收束 | 审计保留；`next=Stop` |
| [`T-MLDSA-V0.yaml`](T-MLDSA-V0.yaml) | **旧壳**（三算子 v0） | 保留审计；非现行；勿删 |

Γ 源：[`../capability-graph/graph.yaml`](../capability-graph/graph.yaml)。  
约定：**同时只允许一份「现行」CT** 推进同一实验焦点；新开 T 时在本表切换现行指针。  
Verify 边界/方案：[`../../notes/F204-ML-DSA-87-Verify_internal-边界与查缺.md`](../../notes/F204-ML-DSA-87-Verify_internal-边界与查缺.md) · [`../../notes/F204-ML-DSA-87-Verify_internal-aiv-ntt实现方案.md`](../../notes/F204-ML-DSA-87-Verify_internal-aiv-ntt实现方案.md)。  
Sign 边界/方案：[`../../notes/F204-ML-DSA-Sign_internal-边界与业界实践.md`](../../notes/F204-ML-DSA-Sign_internal-边界与业界实践.md) · [`../../notes/F204-ML-DSA-87-Sign_internal-aiv-ntt实现方案.md`](../../notes/F204-ML-DSA-87-Sign_internal-aiv-ntt实现方案.md)。
