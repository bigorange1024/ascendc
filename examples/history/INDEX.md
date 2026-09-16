# examples/history — examples 侧历史资料架

> **用途**：装 **曾绿、无已知运行时卡死**、但 **路线已不再用作交付入口** 的 examples 算子。  
> **建立**：2026-09-16（ML-KEM-1024 KeyGen 闲置归档）

## 与 `frozen/` 的硬差

| | [`history/`](.) | [`frozen/`](../frozen/INDEX.md) |
|--|-----------------|----------------------------------|
| 语义 | 闲置归档 / 路线退役 | **否决或不可再用**（含未根因的 NPU 卡死风险） |
| 可否参考 | 可当背景阅读；**勿当当前交付入口** | **禁止使用、禁止参考实现/路线** |
| 命名 | `history-<原前缀>-…` | `frozen-exp-*` / `frozen-stable-*` + 必有 `FROZEN.md` |

**禁止**：把卡死未根因、错误拼装、禁复用用例丢进本目录——那些进 `frozen/`。

## 与 graph-tests/history 的分工

- **本目录**：`examples/{stable,incubating}` 迁出的历史算子树  
- **[`graph-tests/history/`](../../graph-tests/history/INDEX.md)**：图谱战役 / 旧 FIXED 积木  
- **当前交付入口（examples 外）**：[`graph-tests/`](../../graph-tests/INDEX.md) FIXED 十二算子（Ops12）

---

## 2026-09-16 — ML-KEM-1024 KeyGen 闲置

| 目录 | 原路径 | 迁入原因 | 继任（非 examples） |
|------|--------|----------|-------------------|
| [history-stable-fips203-mlkem-pke-keygen-k4/](history-stable-fips203-mlkem-pke-keygen-k4/) | `examples/stable/…/stable-fips203-mlkem-pke-keygen-k4` | 旧 2-launch stable 路线不再用；**无**已知 NPU 卡死 | [`kg_cann_ntt/KG16`](../../graph-tests/kg_cann_ntt/) · [`AK-G`](../../graph-tests/aiv-kem-vector-sim/) |
| [history-stable-fips203-mlkem-kem-keygen-k4/](history-stable-fips203-mlkem-kem-keygen-k4/) | `…/stable-fips203-mlkem-kem-keygen-k4` | 同上（Alg.19） | [`KK07`](../../graph-tests/kg_cann_ntt/) · [`AK-K`](../../graph-tests/aiv-kem-vector-sim/) |
| [history-exp-fips203-mlkem-pke-keygen-k4/](history-exp-fips203-mlkem-pke-keygen-k4/) | `examples/incubating/…/exp-fips203-mlkem-pke-keygen-k4` | 晋级前副本随 stable 一并闲置 | 同上 |
| [history-exp-fips203-mlkem-kem-keygen-k4/](history-exp-fips203-mlkem-kem-keygen-k4/) | `…/exp-fips203-mlkem-kem-keygen-k4` | 同上 | 同上 |
| [history-exp-sepolyvec8-ntt-k8/](history-exp-sepolyvec8-ntt-k8/) | `…/exp-sepolyvec8-ntt-k8` | **已过时**；纯 \(k{=}8\) NTT 对照不再作活跃入口 | [`kg_cann_ntt/`](../../graph-tests/kg_cann_ntt/) · polyvec8 探针 |

各包见目录内 `HISTORY.md`。
