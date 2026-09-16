# 2026-09-16 — examples 1024：KeyGen→history，Enc/Dec/KEM→frozen

**范围**：仅 `examples/`（**未**动 `ascendc-tests/`）。

## 判决

| 算子 | 去向 | 理由 |
|------|------|------|
| PKE KeyGen · KEM KeyGen（stable + incubating 副本） | [`examples/history/`](../../examples/history/INDEX.md) | 曾绿；**无**已知运行时卡死；只是旧路线不再用 |
| Encrypt · Decrypt · Encaps · Decaps(+ct)（stable + incubating 副本） | [`frozen-stable-mlkem-1024-enc-decaps`](../../examples/frozen/frozen-stable-mlkem-1024-enc-decaps/FROZEN.md) · [`frozen-exp-mlkem-1024-enc-decaps`](../../examples/frozen/frozen-exp-mlkem-1024-enc-decaps/FROZEN.md) | NPU 卡死 **根因未找到** → 只能认为本路线 **不可用** |

**仍留 incubating**：NTT / compress / stage 等积木（非六算子交付）。

**交付入口**：[`graph-tests/`](../../graph-tests/INDEX.md) Ops12 FIXED。

脚本默认路径已改指向 history/frozen（历史兼容）；**非**上机推荐。
