# ascendc-tests — 实验探针（v1.0 后精简）

| 规则 | 说明 |
|------|------|
| **定位** | **SHA3 / SLH-DSA** 相关实验与平台哈希玩具；**不是** ML-KEM/ML-DSA 交付入口 |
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
| [**probe-f205-slhdsa-shake128-keygen-device/**](probe-f205-slhdsa-shake128-keygen-device/) | FIPS 205 SLH-DSA-SHAKE-128s/f AscendC 实验（KeyGen/Sign/Verify） |
| [**probe-f205-slhdsa-shake128-host/**](probe-f205-slhdsa-shake128-host/) | liboqs Host smoke（辅） |

其余原本层探针（KEM/DSA/toy/MULTI_INST 等）已迁入 **`history/`**（2026-10-08）。回溯亦可用 tag **`v1.0`**。
