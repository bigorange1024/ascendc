# PLAN · cann-ntt Encrypt/Encaps → **1 Host launch**（SIM 优先）

> **开刀日**：2026-09-13  
> **用户意图**：设计完整实验；知识积累+图谱化；充分参考过往经验与 cannbot-skills；**subagent 在 SIM 上试能否 1-launch**。  
> **本战役范围**：**仅 cpu + SIM**（`SIM_DIRECT=1`）。**禁止**本战役占 NPU / `-r npu`。  
> **Git**：不擅自开分支 / commit / push（用户另令再动）。

---

## 0. 目标与非目标

| 项 | 内容 |
|----|------|
| **目标** | cann-ntt **Encrypt/Encaps** Host launch **2→1**；算法全在设备（含 Encaps FO）；Host 仅 I/O |
| **正确性** | `c`（Encaps 另加 `K`）≡ liboqs **max=0** |
| **审计** | `host_launch_count==1`（硬门禁，失败即红） |
| **I/O** | 仍遵守 Rule：仅算法输入 + LUT；中间态不落 Host 可读 bin；计算期不外传 |
| **非目标** | 本战役不追求 NPU 性能数字；不改 AIV 线（AIV 已是 1-launch）；不把 8-launch 接线版当对照终点 |

---

## 1. 过往经验（必须继承）

### 1.1 少 launch 战役（已收口对照）

见 [`../encrypt-encaps-low-launch/`](../../encrypt-encaps-low-launch/INDEX.md)：

| 路线 | Host launch | 状态 |
|------|-------------|------|
| AIV Encrypt/Encaps | **1** | SIM PASS（对照资产） |
| cann-ntt EN15/EP06 | **2** | SIM PASS（**本战役起点**） |

当时锁定 cann-ntt=2 是**交付门槛**，不是「物理不可再融」。

### 1.2 Decrypt 1-launch（成功范式）

[`../../dec_related/RB-D09-decrypt-1launch/`](../../dec_related/RB-D09-decrypt-1launch/STATUS.md)：

- **独立新树**，不改上一刀源树  
- 同核：Prep(AIV) → `SyncAll`（Wait 环外）→ Cube 段 flag∈{1,3}  
- **禁 SoftSync**；禁 GATE 4/8 作主握手  
- 先验 sync 形态，再 cpu，再 sim，再（他战役）NPU×30  

### 1.3 EN15 拆分理由（要证伪/绕过）

`enc_compute_l2.cpp` 头注释：

- 用户曾锁 launch=2；否决 8×launch  
- **未采用**：把 **SampleNTT 融进本 MIX**  
- 禁 GATE 4/8  

L1 已是「MIX 占位、AIC 空 return、AIV 做 SampleNTT+CBD」。  
L2 已是「同核多段 + `SyncAll`」。  
→ **主假说**：把 L1 AIV 段接到 L2 前缀，中间一次 `SyncAll`，Host 只 launch 一次。

### 1.4 cannbot / 工程 Skill

| 来源 | 用法 |
|------|------|
| `.cursor/skills/ascendc-engineering-notes` | MIX：阶段间 GM 可见 + CrossCore / `SyncAll`；勿只靠 CPU 顺序 |
| `.cursor/skills/ascendc-delivery` / pre-research | 本战役在 `graph-tests/`，**非** `examples/` 晋级 |
| 历史 `sync_audit.json`（launch-reduce / EN07/EN09） | 融核前后对照红线；能跑 `sync_audit.py` 则跑，否则人工 Checklist |
| `docs/notes/*-cannbot-rebuild-kb.md` | 指向工程 KB；反卡死拓扑 |

---

## 2. 融合假说（主路 / 退路）

### H1（主攻）— 单 MIX 前缀融合

```
Host: H2D(算法输入+LUT) → ACLRT_LAUNCH(enc_fused_1) ×1 → Sync → D2H(c)
Device:
  Phase0 AIV: SampleNTT(ρ)→Â + CBD→y/e1/e2     | AIC idle
  SyncAll
  Phase1+: 现有 L2（NTT→matvec→dot→INTT→μ←m→pack）
```

**风险**：UB/`TPipe` 跨段寿命；flag 与 L1 占位冲突；核变胖 SIM 超时/挂。  
**证伪条件**：SIM hang / c max≠0 / launch≠1。

### H2（退路）— 仍 2-launch，但去掉 Host mid-sync 气泡

仅当 H1 SIM 连续失败：保留 2 kernel，研究是否可 **不 Synchronize** 连续 launch（同 stream 依赖）。  
**不作为本战役成功定义**（成功定义仍是 Host launch 计数=1）。

### H3（对照，不新写）

AIV `AE-E` / `AE-P` 已 1-launch：只作正确性/外形对照，**禁止**把 AIV 核抄进 cann-ntt 树冒充融合。

---

## 3. 波次（完整实验过程）

```
W0 基线钉死（EN15/EP06 仍 2-launch 绿）
  ↓
W1 Encrypt 新树 EN16：融核 + host_launch==1
  ↓ cpu golden
  ↓ SIM_DIRECT=1 sim（对拍 c）
  ↓ 写 FEEDBACK / 更新图谱
  ↓
W2 Encaps 新树 EP07：设备 FO+Decode+Encrypt 单 launch（终态；中间曾短暂 Host FO）
  ↓ cpu + sim（c/K）
  ↓
W3 知识收口：KB + GRAPH + INDEX +（可选）HANDOFF
  ↓
（他战役）NPU×30 + lean msprof Σ — 本 PLAN 不排期
```

### W0 — Baseline（≤1h）

| 刀 | 动作 | 出口 |
|----|------|------|
| EE1-W0 | `EN15` / `EP06`：`bash run.sh -r cpu` 与 `SIM_DIRECT=1 … -r sim` 冒烟或引用既有 PASS 日志 | 确认起点仍绿；记录 launch=2 |

### W1 — Encrypt 1-launch（主实验）

| 刀 | 动作 | 出口 |
|----|------|------|
| EE1-E0 | **复制** `EN15-encrypt-2launch` → `EN16-encrypt-1launch`（独立新树） | 目录存在；不改 EN15 |
| EE1-E1 | 实现 `enc_fused_1`：内联/调用 L1 体 + `SyncAll` + L2 体；`main` 仅 1×`ACLRT_LAUNCH_KERNEL` | 编译过 |
| EE1-E2 | cpu：`c≡liboqs max=0`；打印 `host_launch_count=1` | PASS 或记证伪 |
| EE1-E3 | SIM：同上；日志进 `tasks/EE1-E1-encrypt-fuse/logs/` | PASS / FAIL / HANG |
| EE1-E4 | FEEDBACK + 更新 GRAPH 边（假说→证据） | 图谱有实测节点 |

### W2 — Encaps 1-launch

| 刀 | 动作 | 出口 |
|----|------|------|
| EE1-P0 | 复制 `EP06` → `EP07-encaps-1launch`；设备 Encrypt 换成 EN16 核 | 树就绪 |
| EE1-P1 | cpu+sim：`c/K≡liboqs`；launch=1 | PASS/FAIL |

### W3 — 收口

- 更新本目录 `QUEUE.md` / `KB.md` / `GRAPH.md`  
- 回写 `graph-tests/INDEX.md` 主线指针  
- **不**自动改旧战役「锁定 launch=2」文案为失败；标注「2=已交付；1=追试」

---

## 4. 门禁 Checklist（每刀）

- [ ] 独立新树（不改 EN15/EP06 源）  
- [ ] I/O Rule：无中间态 bin 输入；无计算期 D2H 再 H2D  
- [ ] `host_launch_count==1`（SIM/NPU 路径）  
- [ ] liboqs max=0  
- [ ] 禁 GATE 4/8；CrossCore 仅沿用 L2 已验证 flag 集  
- [ ] `SyncAll` 不放在 CrossCore Wait 环内（对齐 D09）  
- [ ] 日志与 FEEDBACK 落盘；图谱边更新  

---

## 5. Subagent 编排

| Agent | 职责 | 并行 |
|-------|------|------|
| **sim-encrypt-1launch** | W1：建 EN16、融核、cpu+SIM | 主 |
| **kb-graph-scribe** | 扫 D09/EN15/低 launch 战役，补全 KB 边与风险表；盯 FEEDBACK | 与主并行 |
| **sim-encaps-1launch** | W2：仅当 W1 SIM PASS 后启动 | 串行接龙 |

主会话：维护 QUEUE 状态机；合并 FEEDBACK；不替 subagent 重写核，除非证伪需改假说。

---

## 6. 成功 / 证伪 / 停损

| 结果 | 定义 | 下一步 |
|------|------|--------|
| **强成功** | Encrypt+Encaps SIM launch=1 且对拍绿 | 另开 NPU 战役 |
| **半成功** | 仅 Encrypt SIM 1-launch 绿 | Encaps 继续；或记录 FO 编排阻塞 |
| **证伪 H1** | 融核必挂或必错（≥2 次可复现） | 停 H1；写证伪进 KB；可选评估 H2 |
| **停损** | SIM 单次墙钟 > 预算（默认 45min）无进展 | 留最小复现 + 停 |

---

## 7. 产物路径

```
graph-tests/enc_cann_ntt/encrypt-encaps-1launch-sim/
  PLAN.md INDEX.md QUEUE.md GRAPH.md KB.md
  tasks/EE1-W0-baseline/
  tasks/EE1-E1-encrypt-fuse/   # FEEDBACK.md logs/
  tasks/EE1-P1-encaps-fuse/
graph-tests/enc_cann_ntt/EN16-encrypt-1launch/   # 实现树（subagent 建）
graph-tests/enc_cann_ntt/EP07-encaps-1launch/    # 实现树（W2）
```
