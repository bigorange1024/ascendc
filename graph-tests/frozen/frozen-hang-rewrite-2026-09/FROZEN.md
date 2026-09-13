# FROZEN — Encrypt hang 探针线（否决 / 不可再用）

| 字段 | 内容 |
|------|------|
| **冻结日** | 2026-09-13 |
| **原路径** | 仓库根 `graph_tests/`（toys / npu_suite / 工单） |
| **本目录** | `graph-tests/frozen/frozen-hang-rewrite-2026-09/` |
| **性质** | **否决实验路线 + 不可再用用例 + 旁路实现** |

## 为何冻结（判决）

1. 本树是 2026-09 **Encrypt hang 取证探针**（`toys/toy-e01…e20`、`npu_suite`），用来摸 SynchronizeStream / TRACE / FSM，**不是**现行交付实现。  
2. 现行 Encrypt/Encaps 已锁定双版本：  
   - cann-ntt：`EN16-encrypt-1launch` / `EP07-encaps-1launch`  
   - AIV：`AE-E-encrypt` / `AE-P-encaps`  
3. 继续跑、抄、fork 这些 toys / suite **会把旁路拓扑带回活跃线**，与 1-launch 全设备契约冲突。

## 本目录含什么（均为关闭附件）

| 子树 | 含义 |
|------|------|
| `toys/toy-e*` | **不可再用的探针用例**（错误/旁路实现形态） |
| `npu_suite/` | 旧上机包装（绑定上述 toys） |
| `_inbox/` / `_outbox/` | 该否决线工单纸面 |
| 计划 / CHARTER 等 md | 该线关闭上下文（非活跃规范） |

## 继任（唯一合法活跃入口）

| 用途 | 路径 |
|------|------|
| 试验场 | [`../../INDEX.md`](../../INDEX.md) |
| cann-ntt 交付 | [`../../enc_cann_ntt/`](../../enc_cann_ntt/) |
| AIV 交付 | [`../../aiv-kem-vector-sim/`](../../aiv-kem-vector-sim/) |
| 收官叙事（可读） | [`../../../docs/research/Encrypt-NPU粘性挂-探索收官-2026-09__br-kem-2launch-sticky-1534/`](../../../docs/research/Encrypt-NPU粘性挂-探索收官-2026-09__br-kem-2launch-sticky-1534/) |

## 禁令（与 `ascendc-tests/frozen` 同级）

- **禁止使用**：不得编译、SIM/NPU 跑测、接入 CI、当上机入口。  
- **禁止参考实现/路线**：不得抄 kernel/host/同步拓扑到活跃目录；不得当模板 fork。  
- **允许**：只读本 `FROZEN.md` 与 [`../INDEX.md`](../INDEX.md)，弄清**为何关闭、继任是谁** —— 读完即退。

治理：[研究路线与frozen治理.md](../../../docs/notes/研究路线与frozen治理.md) · Rule §`**/frozen/`**。
