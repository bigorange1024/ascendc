# EXPERIENCE_MAP · cann-ntt Encrypt/Encaps launch 收敛

> 时间线：**8 → 2 → 试 1**（Host `ACLRT_LAUNCH_KERNEL`）。  
> 范围：知识映射；**不**替代各战役 STATUS/FEEDBACK。  
> 姊妹文档：[../PLAN.md](../PLAN.md) · [../KB.md](../KB.md) · [../GRAPH.md](../GRAPH.md) · [SYNC_CHECKLIST.md](SYNC_CHECKLIST.md)

## 1. 总览轴

```text
EN13 等积木接线          low-launch 交付           本战役（SIM）
Host launch = 8    →     cann-ntt = 2         →    试 cann-ntt = 1
                         AIV      = 1（对照）      （H1 假说）
                              ↑
                         Decrypt D09 已先行 1-launch（NPU×30）
```

| 阶段 | 代表资产 | Host launch | 状态 | 一句话 |
|------|----------|-------------|------|--------|
| **8** | `EN13-encrypt-liboqs-cross` 等接线 | 8 | 积木可绿；**否决交付形态** | 多 launch = 天然全局同步，易联调、非目标外形 |
| **2** | `EN15` / `EP06` | 2 | **交付 PASS**（cpu+SIM，liboqs） | L1 prep + L2 compute；对齐工程 KB「短 CrossCore」 |
| **试 1** | `EN16` / `EP07`（本战役） | 1（目标） | **实验中** | L1 前缀融进 L2；仅 cpu+SIM；禁 NPU |
| 旁路对照 | AIV `AE-E` / `AE-P` | 1 | PASS | 向量路线已 1；**禁止**抄核冒充 cann-ntt 融合 |
| 范式先行 | `RB-D09-decrypt-1launch` | 1 | PASS_NPU×30 | Prep→SyncAll→Cube；Encrypt 可借段序不可借体重 |

## 2. 8 → 2（少 launch 战役）

**战役**：[`../../../encrypt-encaps-low-launch/`](../../../encrypt-encaps-low-launch/INDEX.md)（2026-09-12 收口）。

| 决策 | 内容 |
|------|------|
| 锁定 | AIV=1；cann-ntt=**2**；只做 SIM |
| 做法 | **新树** EN15/EP06；勿在 EN13 原地改 launch 假绿 |
| L1 | SampleNTT+CBD；MIX 占位 AIC 空 return |
| L2 | NTT→matvec→dot→INTT→pack；SyncAll 在 Wait 环外；flag 1/2/3 |
| 纠偏 | 禁 Host mid Â→Âᵀ；改设备换下标 |
| I/O | 仅 ek/m/r+LUT；设备产 y/e/μ |

**继承教训**：2 是交付门槛与风险边界，不是物理学终点；「未采用 SampleNTT 融进本 MIX」写在 L2 头注释，留给试 1 证伪。

## 3. 2 → 试 1（本战役）

**战役**：本目录（2026-09-13 OPEN）。

| 假说 | 内容 | 成功定义 |
|------|------|----------|
| **H1** | Phase0=L1 AIV 体 → SyncAll → Phase1+=L2 | `host_launch_count==1` ∧ liboqs max=0 |
| H2 | 双 launch 去 mid-sync | **不是**成功定义 |
| H3 | 对照 AIV | 不新写、不抄核 |

波次：W0 钉 EN15/EP06 → W1 EN16 → W2 EP07 → W3 知识收口；NPU 另战。

## 4. Decrypt 范式如何插入轴

```text
… → T25/T28/T29 多 launch Decrypt
         → LR-DC-F2 / RB-D09：1-launch Prep+NTT+INTT（2026-09-10 NPU×30）
                ↘ 段序/禁令被 PLAN 引用为 Encrypt H1 模板
```

可复制：独立新树、顶层 SyncAll、短 flag、禁 SoftSync、审计阶梯。  
不可复制：低估 SampleNTT+CBD 的 UB/SIM 成本；把 NPU×30 提前进本 SIM 战役。

## 5. 与工程 KB 默认的关系

[`ascendc-engineering-kb.md`](../../../../docs/notes/ascendc-engineering-kb.md) §2：

> 默认短 CrossCore：**无 CC 的 prep 与 MIX 分 launch** …  
> **何时可破**：握手已极短、无半写、且有 NPU×N + 性能数据 → **新决策**。

| 点 | 含义 |
|----|------|
| 2-launch EN15 | **遵循**默认 |
| D09 1-launch | Decrypt **已破例**并有 NPU×30 |
| Encrypt H1 | **试破例**；本战役只有 SIM → 即使绿也只是「SIM 有条件支持」，升格默认须另决策 |
| OPENQ-1 | 见 GRAPH：默认句 vs 破例边界未关 |

## 6. 失败模式在时间线上的位置

| 何时易犯 | 模式（KB F\*） |
|----------|----------------|
| 停在 8 | F7 接线当交付 |
| 做 2 时 | F4 Host Âᵀ；F5 中间态 bin；F3 引入 GATE |
| 试 1 时 | F1 SyncAll∈Wait；F2 SoftSync；F10 胖核；F12 抄 AIV；F11 误信假阳性 |

## 7. 指针速查

| 要找 | 去哪 |
|------|------|
| 少 launch 出口表 | `encrypt-encaps-low-launch/INDEX.md` |
| EN15/EP06 实现头注释 | `enc_cann_ntt/EN15-…/{enc_prep_l1,enc_compute_l2,main}.cpp` |
| D09 段序 | `dec_related/RB-D09-decrypt-1launch/LAYOUT.md` |
| 反卡死案例 | `docs/notes/MIX-Encrypt-Encaps-反卡死拓扑技术总结.md` |
| Encrypt KB 入口 | `docs/history/notes/Encrypt-cannbot-rebuild-kb.md` → engineering-kb |
| 本战役假说/门禁 | `../PLAN.md` |
