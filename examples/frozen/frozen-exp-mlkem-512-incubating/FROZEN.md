# ⛔ 已冻结（2026-09-16）

**原路径**：`examples/incubating/ml-kem/ml-kem-512/`  
**冻结类型**：**风险冻结 / 暂停维护**（非整参组路线废弃；Encaps/Decaps **NPU 卡死风险**未排除）

## 冻结原因

| 类别 | 说明 |
|------|------|
| **NPU 卡死** | 预研与 stable 算子均出现 **Encaps / Decaps 卡死**；512 **未上机充分验证**，不能排除同构风险 |
| **交付闸门** | 用户判决：先冻结当前 **512 incubating 整包**，避免继续当活跃入口或上机默认路径 |
| **历史成绩保留** | P0–P3 / W4+glue（含 liboqs-512）在 CPU/`SIM_DIRECT` 曾全绿；本冻结**不否定** SIM 绿，只关闭活跃维护与上机推荐 |

## 禁令

- **禁止**将本目录作活跃 `exp-*` 入口、上机默认路径或新参数组模板。  
- **禁止**抄本目录核/Host 编排进新的活跃 `exp-*` / `stable-*`（除非用户明示解冻并指定继任规格）。  
- **允许**：只读 `FROZEN.md` / 本包 `INDEX.md` / 各 exp `STATUS.md` 与 customspec 作**风险与历史**查阅。

## 继任（活跃）

- **ML-KEM-1024 预研**：[`../../incubating/ml-kem/ml-kem-1024/`](../../incubating/ml-kem/ml-kem-1024/INDEX.md)  
- **ML-KEM-1024 定型**：[`../../stable/ml-kem/ml-kem-1024/`](../../stable/ml-kem/ml-kem-1024/INDEX.md)  
- **1-launch / hang 相关图谱**：[`../../../graph-tests/enc_cann_ntt/`](../../../graph-tests/enc_cann_ntt/INDEX.md) · [`../../../graph-tests/aiv-kem-vector-sim/`](../../../graph-tests/aiv-kem-vector-sim/INDEX.md)

解冻须用户明示；解冻前须完成 **NPU Encaps/Decaps** 卡死根因或等价闸门。
