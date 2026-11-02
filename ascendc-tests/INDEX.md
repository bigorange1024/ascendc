# ascendc-tests — 实验探针（v1.0 后精简）

| 规则 | 说明 |
|------|------|
| **定位** | **SHA3 / SLH-DSA** 相关实验与平台哈希玩具；**不是** ML-KEM/ML-DSA 交付入口 |
| **SLH 命名** | 设备探针用 `probe-f205-slhdsa-shake-device`（**不**把参数组/单模式写进目录名）；参数=`SLH_PARAM`，模式=`SLH_MODE` |
| **交付** | [`../examples/stable/`](../examples/stable/INDEX.md) |
| **冒烟** | [`../examples/add_custom/`](../examples/add_custom/INDEX.md) |
| **闲置** | [`history/`](history/) — 本地考古；**不推远程主线** |
| **废弃** | [`frozen/`](frozen/) — 本地只读；**不推远程主线** |

**共用原语**：[`../library/shared/`](../library/shared/INDEX.md)。

---

## 本层保留（推送）

| 目录 | 简述 |
|------|------|
| [**pass-shake128-ops-math-toy/**](pass-shake128-ops-math-toy/) | 共享核 SHAKE128 |
| [**pass-shake256-ascendc-toy/**](pass-shake256-ascendc-toy/) | 共享 SHAKE256 |
| [**probe-f205-slhdsa-shake-device/**](probe-f205-slhdsa-shake-device/) | FIPS 205 SLH-DSA-SHAKE AscendC 实验（`SLH_PARAM`×`SLH_MODE`；现行 128s/f） |
| [**probe-f205-slhdsa-shake-hash-batch/**](probe-f205-slhdsa-shake-hash-batch/) | E1 Bridge：SLH 形参短消息 batch SHAKE256（`SLH_BATCH`；`C-SLHDSA-SHAKE-BATCH-BRIDGE`） |

其余原本层探针（KEM/DSA/toy/MULTI_INST 等）已迁入 **`history/`**（2026-10-08）。  
**Host liboqs smoke**（原 `probe-f205-slhdsa-shake-host`）已闲置 → [`history/probe-f205-slhdsa-shake-host/`](history/probe-f205-slhdsa-shake-host/)（2026-10-08；不推远程）。回溯亦可用 tag **`v1.0`**。

> **Ascend 950 批处理**已迁出本层 → [`../ascend950-tests/INDEX.md`](../ascend950-tests/INDEX.md)（`probe-f203-mlkem-batch-950` / `probe-f204-mldsa-batch-950`）。与本层 910 SHA3/SLH **物理隔离**；勿在本层再开 950 目录。
