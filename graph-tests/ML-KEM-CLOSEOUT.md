# ML-KEM（Alg.13–18）完整开发 · 收尾清单

> **状态**：开发主线已闭环（SIM + NPU×30 + ΣTD）；本文件是**收尾准备**，不是再开一战役。  
> **日期**：2026-09-14  
> **范围**：FIPS 203 Alg.13–18 × cann-ntt / aiv-ntt = **12 算子**；参数 **ML-KEM-1024（k=4）**。

## 0. 已锁定（不要再拆）

| 门禁 | 状态 | 指针 |
|------|------|------|
| I/O 契约 Alg.13–18 | 锁 | [`IO-CONTRACT-alg13-18.md`](IO-CONTRACT-alg13-18.md) |
| 12/12 SIM | PASS | [`OPS12-RUNBOOK.md`](OPS12-RUNBOOK.md)；`scripts/ops12_sim_matrix.sh` |
| 12/12 NPU 编一次×30 | PASS / hang=0 | [`qa/2026-09/2026-09-14-ops12-npu30-task-duration.md`](../qa/2026-09/2026-09-14-ops12-npu30-task-duration.md) |
| 性能主口径 | Σ Task Duration | [`qa/active_metrics_summary.md`](../qa/active_metrics_summary.md) §B |
| 交付形态 | Host launch=1；禁 SoftSync；禁 Host 中间态 | FIXED 目录见 [`INDEX.md`](INDEX.md) |
| 机制图 | cann / aiv Encrypt 已重做可读；工程总图在 | [`docs/rg-encrypt-cann-ntt.yaml`](../docs/rg-encrypt-cann-ntt.yaml) · [`docs/rg-encrypt-aiv-vector.yaml`](../docs/rg-encrypt-aiv-vector.yaml) · [`docs/rg-ascendc-engineering.yaml`](../docs/rg-ascendc-engineering.yaml) |

**FIXED 12 算子（只读入口）**

| Alg | cann-ntt | aiv-ntt |
|-----|----------|---------|
| 13 PKE KeyGen | `kg_cann_ntt/KG16-pke-keygen-1launch` | `aiv-kem-vector-sim/AK-G-pke-keygen` |
| 14 Encrypt | `enc_cann_ntt/EN16-encrypt-1launch` | `aiv-kem-vector-sim/AE-E-encrypt` |
| 15 Decrypt | `dec_cann_ntt/DN16-decrypt-1launch` | `aiv-kem-vector-sim/AD-D-decrypt` |
| 16 KEM KeyGen | `kg_cann_ntt/KK07-kem-keygen-1launch` | `aiv-kem-vector-sim/AK-K-kem-keygen` |
| 17 Encaps | `enc_cann_ntt/EP07-encaps-1launch` | `aiv-kem-vector-sim/AE-P-encaps` |
| 18 Decaps | `dec_cann_ntt/DP07-decaps-1launch` | `aiv-kem-vector-sim/AD-P-decaps` |

## 1. 收尾待办（按优先级）

### P0 · 文档与入口收口（本周可做完）

- [x] 本清单挂到 [`INDEX.md`](INDEX.md) 顶栏（已挂则勾）
- [ ] 写一页 **读者入口**：契约 → FIXED 表 → Ops12 跑法 → ΣTD 表 → 两线机制图（可并入 INDEX 或 `docs/notes/`）
- [ ] Encrypt cann/aiv KB 头与图谱交叉链接无死链
- [ ] PR #18 描述与「开发完成 / 仅余仓库整理」对齐；是否 `ready for review` 由人工定

### P1 · 仓库卫生（开发后整理，不改核）

- [x] **第一批** REFERENCE 整包迁入 [`history/`](history/INDEX.md)：`kg_related` · `dec_related` · `*-rebuild-ops` · `launch-reduce-ops` · `encrypt-encaps-low-launch` · `enc-encaps-cann-ntt-sim` · `decrypt-scalar-opt` · `decrypt-softsync-toy`
- [x] `history/INDEX.md` 写清「从哪迁来、为何不是 frozen、继任 FIXED」
- [x] **第二批（方案 A）**：`enc_cann_ntt` 中间积木 → `history/enc_cann_ntt-bricks/`（保留 EN16/EP07 + `encrypt-encaps-1launch-sim/`）；`aiv_ntt/AV01` → `history/aiv_ntt/`
- [x] KeyGen F203 头 vendor 进 `kg_cann_ntt/vendor/f203/`（自 `pass-test-f203-*` 拷贝；CMake 改指本地）
- [x] **第三批**：旧推理图谱 → `docs/history/rg/`；cannbot/hang 笔记 → `docs/history/notes/`；旧战役 PLAN/QUEUE/CAMPAIGN → `graph-tests/history/campaigns/`
- [x] `toys/`：**不迁**——本职就是测基本能力（非交付、非归档候选）
- [ ] 清理无跟踪垃圾：`qa/artifacts/ops12-live-*`、临时 waiter、误改 `library/documents/*`（勿进交付 commit）
- [ ] 确认 `thirdparty/` 推理图谱 skill 仍 gitignore，不进 PR

### P2 · 与 `examples/` 关系（需显式决策）

现有 `examples/stable/ml-kem/...` **六算子已清空**（2026-09-16）：

- KeyGen → [`examples/history/`](../examples/history/INDEX.md)（闲置）
- Enc/Dec/Encaps/Decaps → [`examples/frozen/frozen-*-mlkem-1024-enc-decaps/`](../examples/frozen/frozen-stable-mlkem-1024-enc-decaps/FROZEN.md)（卡死未根因 → 不可用）
- 768/512 incubating 整包已冻结

graph-tests FIXED **尚未**按 `#交付#` 晋级 `examples/stable`。

- [x] 决策（用户 2026-09-16）：旧 examples 1024 六算子 **不再当交付**；KeyGen 闲置、其余冻结
- [ ] 决策 A′：本阶段 **只锁 graph-tests FIXED**，新 examples stable 另开 `#交付#`
- [ ] 决策 B：挑选一条路线（建议 cann-ntt）晋级新 `examples/stable`（须用户 `#交付#`）  
- [ ] 无论 A′/B：写明「权威对拍 = liboqs；性能 = ΣTD」到交付 README
- [ ] `ascendc-tests` 侧对应处置（用户：稍后再说）

### P3 · 可选加固（非门禁）

- [ ] aiv Encrypt/Encaps：INTT/压缩仍是 ΣTD 主因 → 性能优化单另开，不阻塞收尾
- [ ] Decaps 双线 ΣTD 最高 → 仅登记，不在收尾窗内改核
- [ ] 512/768 参数集：本战役范围外；若要做单独立项

## 2. 明确不做（收尾窗内）

- 不再为「再绿一遍」重跑全量 NPU×30（除非回归脚本坏了）
- 不把 REFERENCE 绿核抄回 FIXED
- 不混 cann / aiv 核实现
- 不把 Host wall_sec 写回性能主表

## 3. 建议收尾顺序（执行）

1. P0 入口文档 + PR 文案  
2. P1 history 迁移：**第一～三批已完成**；`toys` 刻意保留为能力探针（不归档）  
3. 人工选 P2 A 或 B  
4. 勾完后在 `qa/YYYY-MM/` 补一条「ML-KEM 1024 双路线开发收尾」纪要，并改 INDEX 顶栏状态为 **CLOSED**

## 4. 一句话结论

**算法与工程门禁已齐（正确 ∧ 不卡 ∧ ΣTD 可解释）；收尾 = 入口文档 + 历史树归档 + examples 晋级决策，不是再写 12 个核。**
