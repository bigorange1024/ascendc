# 2026-11-12 · ML-DSA 单用例选型：主看 AIV，Cube 作对照

关键字：**AIV 主路径** · **单 AIV 优先** · **多核单用例辅助** · **Cube 对照组** · **910B3 = 950PR**

承接：ExpandA 后 Cube SV 重测  
[`2026-11-11-CANNLab-910B3-Cube-SV-ExpandA重测.md`](2026-11-11-CANNLab-910B3-Cube-SV-ExpandA重测.md) ·  
[`2026-11-11-HiDevLab-950PR-Cube-SV-ExpandA重测.md`](2026-11-11-HiDevLab-950PR-Cube-SV-ExpandA重测.md)

## 用户意图（锁定）

**单用例实现主要看 AIV 版**（910B3 与 950PR 同一结论）：

| 优先级 | 形态 | 角色 |
|--------|------|------|
| **1** | **单 AIV**（`aiv-ntt` · `MULTI_INST=1`） | **主实现 / 主读表** |
| **2** | **多核单用例**（`aiv-ntt-shard`） | **辅助用例**（降单用例延迟；非替代单 AIV） |
| **3** | **Cube**（`cube-ntt`） | **对照组**（代码保留、继续采数；不作默认快路径） |

## 依据（摘要）

设备 ExpandA 计入墙后：

- **910B3**：Cube Sign/Verify **6/6 慢于**同参数 AIV。
- **950PR**：除 44 Sign 略快外，其余 SV / KeyGen 亦无整体优势。

旧「Cube SV 多数更快」来自 Host-Â 捷径，已作废。

## 非目标

- **不删** `cube-ntt` / 不并线；对照表与重测脚本仍维护。
- **不**把 shard 宏并进既有单 AIV 树（仍遵 11-02 分目录决策）。
- 本钉针对 **ML-DSA 单用例**；KEM / SLH 另表另论。

## 写回

- by-route 文首选型 + §3/§4 读法  
- `_910B3.md` §5 读法  
- `PERF-950PR-probe-stable-ops-lean.md` 文首  
- `AGENTS.md` 短铁律 · `AGENT_HANDOFF.md`
