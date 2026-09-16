# ascendc-tests/history — 闲置归档

> **用途**：装 **曾经有用、现已不再作为活跃临时探针入口** 的 ascendc-tests 树。  
> **建立**：2026-09-16（`ml-kem/` 整包 + 6 个 hang/握手 `fix-*` 骨架玩具）

## 与 `frozen/` 的差

| | [`history/`](.) | [`frozen/`](../frozen/INDEX.md) |
|--|-----------------|----------------------------------|
| 语义 | 闲置 / 内容过多难区分；路线已退役 | **否决或不可再用** |
| 可否参考 | 可背景阅读；**勿当当前入口** | **禁止使用、禁止参考实现** |

**当前交付（KEM/PKE）**：[`graph-tests/`](../../graph-tests/INDEX.md) Ops12 FIXED。  
本目录未来正式版工程可不收录 `ascendc-tests/`。

---

## 2026-09-16 — ml-kem 整包闲置

| 目录 | 原路径 | 原因 |
|------|--------|------|
| [`ml-kem/`](ml-kem/) | `ascendc-tests/history/ml-kem/` | 积木/device 探针过多难区分；现行算子在 graph-tests Ops12 |

---

## 2026-09-16 — 6× hang/握手 `fix-*`（对现行 Ops12 **无效**）

均为 **不对算法正确性** 的 SIM 骨架 / SoftSync / GATE 探针（hang-rewrite 战役），**不是**现行 Alg.13–18 双路线算子，故闲置：

| 目录 | 原角色 |
|------|--------|
| [`fix-encrypt-skel-mix-chain-toy/`](fix-encrypt-skel-mix-chain-toy/) | Encrypt 任务链骨架 |
| [`fix-encrypt-clean-hostmu-2launch/`](fix-encrypt-clean-hostmu-2launch/) | Encrypt Hostμ 加法重写 |
| [`fix-decrypt-skel-mix-chain-toy/`](fix-decrypt-skel-mix-chain-toy/) | Decrypt fused 握手骨架 |
| [`fix-toy-encrypt-fsm-ntt1/`](fix-toy-encrypt-fsm-ntt1/) | Encrypt NTT CrossCore toy |
| [`fix-toy-decrypt-fsm-softsync1/`](fix-toy-decrypt-fsm-softsync1/) | Decrypt SoftSync toy |
| [`fix-toy-decrypt-fsm-soft-gate1/`](fix-toy-decrypt-fsm-soft-gate1/) | Decrypt SoftSync+GATE toy |
