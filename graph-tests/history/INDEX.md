# graph-tests/history — 历史资料架

> **用途**：装**既不是冻结/错误实现**、**后续大概率也不会再当活跃入口**的材料（旧绿基线、已收口战役 ops、对照积木）。  
> **最后刷新**：2026-09-15（+ 第三批：战役叙事；文档侧图谱见 docs/history）

## 与 `frozen/` 的硬差

| | [`history/`](.) | [`frozen/`](../frozen/INDEX.md) |
|--|-----------------|----------------------------------|
| 语义 | 历史资料 / 闲置归档 | **否决路线 / 错误或不可再用实现** |
| 可否参考 | 可当背景阅读；**勿当当前交付入口** | **禁止使用、禁止参考实现/路线** |
| 命名 | 直接子目录或说明性名字 | `frozen-<名>/` + 必有 `FROZEN.md` |

**禁止**：把否决核、错误拼装、禁复用用例丢进本目录——那些进 `frozen/`。  
**禁止**：把仍在维护的交付线（EN16/EP07、KG16/KK07、DN16/DP07、AE/AK/AD）迁入本目录。

## 目录（2026-09-14 第一批）

| 路径 | 原角色 | 迁入原因 | 继任（活跃 FIXED） |
|------|--------|----------|-------------------|
| [`kg_related/`](kg_related/INDEX.md) | KeyGen 重建积木 RB-K*（多 launch 绿基线） | 已被 1-launch cann-ntt KeyGen 取代；非否决 | [`../kg_cann_ntt/`](../kg_cann_ntt/INDEX.md)（KG16/KK07） |
| [`keygen-rebuild-ops/`](keygen-rebuild-ops/INDEX.md) | KeyGen 重建运营壳 | 随 `kg_related` 收口；无独立交付入口 | 同上 |
| [`dec_related/`](dec_related/INDEX.md) | Decrypt/Decaps 重建积木 RB-D* | 已被 1-launch cann-ntt Decrypt/Decaps 取代 | [`../dec_cann_ntt/`](../dec_cann_ntt/INDEX.md)（DN16/DP07） |
| [`decrypt-rebuild-ops/`](decrypt-rebuild-ops/INDEX.md) | Decrypt 重建运营壳 | 随 `dec_related` 收口 | 同上 |
| [`decrypt-scalar-opt/`](decrypt-scalar-opt/INDEX.md) | Decrypt scalar/握手优化战役 | 旁路性能实验，非 DN16 正典 | DN16；性能见 `qa/active_npu_perf_summary.md` |
| [`decrypt-softsync-toy/`](decrypt-softsync-toy/INDEX.md) | SoftSync/GATE 隔离玩具 | 非交付入口；机制教训已进工程图谱 | `docs/rg-ascendc-engineering.yaml` |
| [`encrypt-rebuild-ops/`](encrypt-rebuild-ops/INDEX.md) | Encrypt 重建任务书 | 战役已收口 | [`../enc_cann_ntt/`](../enc_cann_ntt/INDEX.md)（EN16/EP07） |
| [`encrypt-encaps-low-launch/`](encrypt-encaps-low-launch/INDEX.md) | 少 launch / 2-launch 旧门槛 | 旧门槛=2，非当前终点 | EN16/EP07（launch=1） |
| [`enc-encaps-cann-ntt-sim/`](enc-encaps-cann-ntt-sim/INDEX.md) | cann-ntt SIM 积木强完成战役 | 非 1-launch 交付本体 | EN16/EP07 + `aiv-kem-vector-sim` |
| [`launch-reduce-ops/`](launch-reduce-ops/INDEX.md) | 降 launch 全套计划 | 计划已收口 | Ops12 FIXED 十二算子 |

## 第二批（2026-09-14 · 方案 A）

| 路径 | 原角色 | 迁入原因 | 继任 |
|------|--------|----------|------|
| [`enc_cann_ntt-bricks/`](enc_cann_ntt-bricks/INDEX.md) | EN01–EN15 / EP01–EP06 中间积木 | 只保留 EN16/EP07 活跃交付 | [`../enc_cann_ntt/`](../enc_cann_ntt/INDEX.md) |
| [`aiv_ntt/`](aiv_ntt/INDEX.md)（含 AV01） | 单 AIV NTT 积木基线 | 表已 vendor 进六算子；AV01 不再作活跃入口 | [`../aiv-kem-vector-sim/`](../aiv-kem-vector-sim/INDEX.md) |

## 第三批（2026-09-15 · 旧计划/叙事）

| 路径 | 说明 |
|------|------|
| [`campaigns/`](campaigns/INDEX.md) | 过夜战役书、aiv PLAN/QUEUE/tasks |
| （文档侧）[`../../docs/history/`](../../docs/history/INDEX.md) | 旧 rg 图谱 + cannbot/hang 笔记 |

## 明确不迁（非 history 候选）

| 项 | 原因 |
|----|------|
| [`../toys/`](../toys/INDEX.md) | **刻意保留**：测基本能力（握手/编解码等）；不是交付、也不归档 |
| [`../enc_cann_ntt/encrypt-encaps-1launch-sim/`](../enc_cann_ntt/encrypt-encaps-1launch-sim/) | 用户指定保留在活跃 enc 树 |
| 十二 FIXED 算子 / 契约 / Ops12 | **禁止**入 history |

## 迁入约定

1. 整目录 `git mv`，保留内部相对链接（同批兄弟目录仍互指）。  
2. 指向仓库根 `qa/` / `docs/` 的链接：由 `../../` 改为 `../../../`（多一层 `history/`）。  
3. 根 [`../INDEX.md`](../INDEX.md) 只保留指向本架的一行，不再把这些目录列成活跃 REFERENCE 入口。
