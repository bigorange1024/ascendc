# 2026-11-02 · ML-DSA stable 多核单用例目录决策（已钉 / **已实施**）

关键字：**ML-DSA** · **aiv-ntt-shard** · **非 SLH 同目录双模** · **KEM Â 不做 stable** · **已实施** 9 树

承接：[CANNLab 910B3 重测](2026-11-02-CANNLab-910B3重测-F203204作废清单.md)（DSA shard 有正收益；KEM Â 不宜默认开）· incubating 分片**代码树**仍保留；原 by-route 表7 已迁 [表7 归档](2026-11-02-MLDSA-incubating-a-shard-表7归档.md)。

## 用户意图（锁定）

对 **ML-DSA**：**不要**按 SLH-DSA 那样在同一 stable 算子目录里用宏切「满核多实例 / 多核单用例」。  
改为：在 `examples/stable/ml-dsa/` **每个参数组**下**新建一个目录**，专门放多核单用例（shard）算子实现。  
**ML-KEM**：加速不明显（910B3 remasure）→ **不做** Â 的 stable 多核单用例目录。  
文档决策轮曾约束「只落文档」；**同日晚些用户 GO**：一次性 `#交付#` 拷齐 9 树（见文末「实施记录」）。

## 为何分目录（相对 SLH）

| 对比 | SLH-DSA（现行） | ML-DSA（本决策） |
|------|-----------------|------------------|
| 形态 | 同目录 + `#if` / env 宏（如 `SLH_*_SHARD`）双模 | **独立 sibling 路线目录** |
| 理由 | SLH 图相位与 Host 编排已与同树深度耦合 | DSA shard 是相对完整的另一套 Host 多 launch / 分片契约；并进现有 stable 会大面积碰 910 已交付树 |
| 风险偏好 | 已落地 | **少动既有 stable 业务码**；晋级可整树复制、可单独 INDEX/验收 |

## 推荐命名（钉死草案）

与既有路线名 **`aiv-ntt` / `cube-ntt`** 对齐：参数组下新增 sibling **`aiv-ntt-shard`**（AIV-NTT 谱系的多核单用例交付树）。

```text
examples/stable/ml-dsa/
  ml-dsa-44/
    aiv-ntt/                 # 既有 · 勿改合入 shard
    cube-ntt/                # 既有 · 勿改合入 shard
    aiv-ntt-shard/           # ★ 已建（2026-11-02）
      stable-fips204-mldsa-keygen-aiv-ntt-44-row-shard/
      stable-fips204-mldsa-sign-aiv-ntt-44-a-shard/
      stable-fips204-mldsa-verify-aiv-ntt-44-a-shard/
  ml-dsa-65/
    aiv-ntt/ · cube-ntt/ · aiv-ntt-shard/   # 同上 · 65（已建）
  ml-dsa-87/
    aiv-ntt/ · cube-ntt/ · aiv-ntt-shard/   # 同上 · 87（已建）
```

叶子目录名沿用 incubating 后缀，便于溯源：

| 算子 | incubating 源（活跃） | 拟 stable 叶 |
|------|----------------------|--------------|
| KeyGen | `…/aiv-ntt/exp-fips204-mldsa-keygen-aiv-ntt-{ps}-row-shard/` | `stable-…-keygen-aiv-ntt-{ps}-row-shard/` |
| Sign | `…/aiv-ntt/exp-fips204-mldsa-sign-aiv-ntt-{ps}-a-shard/` | `stable-…-sign-aiv-ntt-{ps}-a-shard/` |
| Verify | `…/aiv-ntt/exp-fips204-mldsa-verify-aiv-ntt-{ps}-a-shard/` | `stable-…-verify-aiv-ntt-{ps}-a-shard/` |

`{ps}` ∈ `{44,65,87}`。

**未采纳别名**（写明以免下轮摇摆）：`shard/`（太泛）、`aiv-shard/`（丢掉 `ntt` 路线对称）、把 shard 塞进现有 `aiv-ntt/` 子树（用户要的是参数组下**新目录**，且易与现行交付混淆）。

## 非目标（显式）

- **ML-KEM**：不为 `examples/stable/ml-kem/` 增加 Â / `a-shard` stable 目录（incubating 代码可保留作对照，默认不开）。  
- **不**把 shard 逻辑宏合并进既有 `stable-fips204-mldsa-*-aiv-ntt-*` 文件。  
- **不**改 `cube-ntt` 为 shard 载体（现行分片探针在 aiv-ntt）。  
- 文档决策轮**曾**不创建目录；实施轮已按用户 GO 复制（仍**不**改既有 `aiv-ntt`/`cube-ntt` 业务码）。

## 状态

**决策已钉 / 已实施（2026-11-02）。** 用户 GO：一次性晋级全部 9 算子（非逐个）。工作区未 commit / 未 push。

## 实施记录（同日追加）

| 项 | 内容 |
|----|------|
| 动作 | incubating `*-row-shard` / `*-a-shard` → `examples/stable/ml-dsa/ml-dsa-{44,65,87}/aiv-ntt-shard/stable-…` |
| 改名 | 目录 / README·STATUS 标题 / `run.sh` SUCCESS / CMake `project()` / customspec 文件名：`exp-`→`stable-`；可执行名仍 `ascendc_kernels_bbit`；`VERIFY_EXP_*` 等宏未改 |
| INDEX | 每参数组 `aiv-ntt-shard/INDEX.md` + 父级 `ml-dsa/` / `ml-dsa-{ps}/` / `examples/stable/INDEX.md` |
| TODO | **T-mldsa-stable-shard-dirs** → 有条件关闭（树齐；待 commit + 全量 CPU/SIM） |
| 非混 | **未**动 950 / ML-KEM |

## 索引刷新

- [`AGENT_HANDOFF.md`](../../AGENT_HANDOFF.md) 锁定块  
- 本月 [`INDEX.md`](INDEX.md) · 总 [`../INDEX.md`](../INDEX.md)  
- [`../TODO.md`](../TODO.md) **T-mldsa-stable-shard-dirs**  
- [`examples/stable/ml-dsa/INDEX.md`](../../examples/stable/ml-dsa/INDEX.md) · 各 `aiv-ntt-shard/INDEX.md`

## CANNLab 910B3 · stable 树 NPU 单例复采（同日追加）

| 项 | 内容 |
|----|------|
| 机 | `cannlab-npu` / `100.102.255.27` · SOCKS · **SoC=910B3**（npu-smi Name 门禁） |
| 同步 | `sync_repo_via_bundle` → tip `4c54a3f5`；再 **rsync** 未提交 `aiv-ntt-shard/` 九树 + 修补后的 `mldsa_shard_*` / `sync_then_run` |
| 脚本 | `SHARD_TREE=stable`（默认）→ stable 路径；`=incubating` 回归；payload 预检缺目录即 fail |
| 矩阵 | PS 44/65/87 × KG/Sign/Ver × base N=1 + shard N=16 · **18/18 PASS** · `rc=0` · 无 keepalive |
| stamp | `mldsa_shard_si_20261102T062402Z` · job `str_dsa_shard_si_20261102_062344` |
| 产物 | `/opt/cursor/artifacts/mldsa_stable_aiv_ntt_shard_910b3_20261102T062402Z/`（SUMMARY / results.tsv / 关键 logs / npu-smi） |
| 表 | [`../pqc_operators_perf_by_route.md`](../pqc_operators_perf_by_route.md) **§7s**（stable · 唯一分片栏）；原 §7 incubating → [表7 归档](2026-11-02-MLDSA-incubating-a-shard-表7归档.md) |
| 非混 | **未**做 950 / ascend950-tests |

**表 7s 摘要（主栏 `T_pipe`@16 · µs）**

| 参数 | KeyGen | Sign | Verify |
|-----:|-------:|-----:|-------:|
| 44 | 978 | 2873 | 1329 |
| 65 | 994 | 2151 | 1679 |
| 87 | 1094 | 2682 | 2045 |

η_ΣTD（vs 同树 base）：KeyGen **2.94 / 3.82 / 4.76×**；Sign **1.39 / 1.32 / 1.45×**；Verify **1.35 / 1.45 / 1.64×**。

## 性能表核对（同日追加 · 交叉链）

| 项 | 结论 |
|----|------|
| by-route **§7s** | 与产物 SUMMARY/results.tsv **逐格一致**（`T_pipe`/T_io/lean ΣTD/η）；**无需改数** |
| by-route **§7** incubating | **已撤出 by-route** → [表7 归档](2026-11-02-MLDSA-incubating-a-shard-表7归档.md)；代码树保留 |
| `_910B3.md` §5/§6 | **不写入**分片 `T_pipe`（仍为 1-launch ΣTD）；仅补入口交叉链 → §7s |
| `aiv-ntt-shard/INDEX.md` ×3 | 补本参数组 `T_pipe`@16 摘要 + §7s 链 |
| `AGENT_HANDOFF` / `qa/INDEX` / `TODO` | 去掉过时「未 commit」；标明 §7s 已入 `main` |
