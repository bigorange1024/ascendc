# KB · cann-ntt 1-launch 知识条目

> 只收 **可证伪 / 可复用** 结论。流水账放各刀 `FEEDBACK.md`。  
> 工程总 KB：[docs/notes/ascendc-engineering-kb.md](../../../docs/notes/ascendc-engineering-kb.md)（Encrypt 指针：[Encrypt-cannbot-rebuild-kb.md](../../../docs/history/notes/Encrypt-cannbot-rebuild-kb.md)）。  
> 本战役细则 Checklist：[docs/SYNC_CHECKLIST.md](docs/SYNC_CHECKLIST.md) · 时间线：[docs/EXPERIENCE_MAP.md](docs/EXPERIENCE_MAP.md)。

## K1 — 外形事实

| ID | 陈述 | 状态 |
|----|------|------|
| K1.1 | AIV Encrypt/Encaps 已在 SIM 以 **1 Host launch** 对拍 liboqs | **成立**（AE-E/AE-P；**固定·AIV 线**） |
| K1.2 | cann-ntt EN15/EP06 以 **2 Host launch** 对拍 liboqs | **成立**（历史对照，非交付终点） |
| K1.3 | EN15 L1→L2 **无**业务中途 H2D；wait≈调度气泡 | **成立**（msprof Task Wait） |
| K1.4 | Decrypt RB-D09 已 **1 launch** 且 NPU×30 | **成立** |
| K1.5 | 少 launch 战役曾把 cann-ntt=2 定为交付门槛；**已被 EN16/EP07=1 超越** | **成立→升格**（2026-09-13） |
| K1.6 | EN13 接线版 = **8** Host launch；已否决为交付形态 | **成立** |
| K1.7 | **固定·cann-ntt**：Encrypt=`EN16`、Encaps=`EP07`（1 launch） | **成立** |
| K1.8 | EN16/EP07 NPU×30 hang=0；lean E2E ≈573.8 / 606.3 µs | **成立**（`1launch_npu_report_20260914`） |

## K2 — 设计约束（继承）

| ID | 陈述 | 来源 |
|----|------|------|
| K2.1 | 禁 GATE 4/8 作主握手 | EN15/L2 头注释；本战役 PLAN |
| K2.2 | `SyncAll` 须在 CrossCore Wait 环外 | D09 LAYOUT；工程 KB 硬禁 |
| K2.3 | 「未采用把 SampleNTT 融进本 MIX」是**历史选择**，待本战役证伪或确认 | `enc_compute_l2.cpp` |
| K2.4 | 生产 I/O 仅算法输入+LUT；中间态不落盘；开场一次 H2D | Rule + EN15 I/O 整改 |
| K2.5 | 禁 SoftSync；禁 flag 5/7 | D09 / toys / 工程 KB |
| K2.6 | CrossCore 仅沿用 L2 已验证 flag 集（cann-ntt：1/2/3） | EN15 L2；勿引入 GATE |
| K2.7 | Âᵀ 语义用**设备侧换下标**；禁 Host mid Â→Âᵀ 捷径 | C1/C2 2026-09-13 纠偏 |
| K2.8 | 独立新树；不改 EN15/EP06/D08 等上一刀源 | D09 / PLAN |

## K3 — 融合假说

| ID | 陈述 | 状态 |
|----|------|------|
| K3.1 H1 | L1 AIV 前缀 + SyncAll + 现 L2 可单 Host launch | **成立（EN16 cpu+SIM）** |
| K3.2 | 若 H1 SIM 可复现挂死/错码 → 记证伪，不硬融 | 规则 |
| K3.3 H2 | 双 launch 去 mid-sync ≠ launch 计数变 1 | 非本战役成功定义 |
| K3.4 | 工程 KB **默认**「无 CC prep 与 MIX 分 launch」；H1 属**破例试验**，须有证据才升为新决策 | 与 K3.1 张力 → OPENQ-1 |
| K3.5 | D09 已对 Decrypt 破例成功（Prep→SyncAll→Cube×2）；Encrypt SampleNTT+CBD 前缀更重，不可直接外推「必成」 | 范式可复用，风险更高 |

## K4 — 技能 / 工具

| ID | 用法 |
|----|------|
| K4.1 | 写 MIX 前读 `ascendc-engineering-notes`：GM 可见性与 CrossCore；勿只靠 CPU 顺序 |
| K4.2 | 有 `sync_audit` 则融核前后跑；无脚本则用 [SYNC_CHECKLIST](docs/SYNC_CHECKLIST.md) 人工审 |
| K4.3 | 实现落 `graph-tests/enc_cann_ntt/`，走 `run.sh -r cpu|sim|npu`；交付锁在 EN16/EP07 | 本战役 |
| K4.4 | 权威交叉 = 同 ISA liboqs；对拍失败先答假绿三问 | Rule / engineering-notes |
| K4.5 | 随机性命名 FIPS **`r`**；禁生产路径 `coins` | 2026-09-13 命名统一 |

## K5 — 实验中填充

| ID | 陈述 | 状态 |
|----|------|------|
| K5.1 | EN16 SIM launch=1 ∧ c max=0 | **成立**（tick≈985821；FEEDBACK EE1-E1） |
| K5.2 | EP07 SIM launch=1 ∧ c/K max=0 | **成立**（tick≈985822；FEEDBACK EE1-P1） |
| K5.3 | Phase0 多 TPipe 在 CPU MIX 上双 SetFlag SIGABRT；单 TPipe+TBuf 修复 | **成立**（EE1-E1 迭代） |
| K5.4 | cann-ntt Encrypt+Encaps 均可在 SIM 以 1 Host launch 对拍 liboqs（强成功） | **成立**（2026-09-13） |
| K5.5 | EN16/EP07 NPU×30 不挂；E2E_COMPUTE_US=573.752 / 606.332 | **成立**（2026-09-14 报告日） |
| K5.6 | 双版本锁定：cann-ntt=EN16/EP07；AIV=AE-E/AE-P | **成立**（用户 2026-09-13） |

---

## K6 — 融核 Checklist（Encrypt H1）

写/改 `enc_fused_1` 前勾选；任一项未勾不得宣称「形态就绪」。

### K6.1 外形与门禁

- [ ] 独立树 `EN16-encrypt-1launch`（从 EN15 复制；**不改** EN15）
- [ ] Host：`ACLRT_LAUNCH_KERNEL` **恰好 1 次**；审计打印 `host_launch_count=1`
- [ ] 开场一次 H2D：`ek_pke|m|r` + LUT；**无**中途业务 H2D；仅 `c` D2H
- [ ] 禁读 `input/{rho,t_hat,e1,e2,mu}.bin` 等中间态（r 为 Alg.14 合法输入，非中间态）
- [ ] 成功定义：`launch==1` ∧ `c≡liboqs max=0`（cpu 再 SIM）

### K6.2 设备段序（对齐 D09，映射 EN15）

| 段 | 角色 | 动作 | 注意 |
|----|------|------|------|
| Phase0 | AIV | SampleNTT(ρ)→Â + CBD→y/e1/e2 | L1 体；AIC idle / 立即 return |
| Phase0b | ALL | `SyncAll()` | **必须**在任何 CrossCore Wait **之外** |
| Phase1+ | MIX | 现 L2：NTT→matvec(换下标≡Âᵀ)→dot→INTT→+e→μ←m→pack | flag 仅 L2 已验集 |

### K6.3 同步 / Flag

- [ ] 禁 SoftSync；禁 GATE 4/8；禁 flag 5/7
- [ ] 每个 `CrossCoreWaitFlag(f)` 的生产者路径在本 launch **必达** `Set(f)`（工程 KB §1）
- [ ] AIC 在 CrossCore Wait 环内 **无** `SyncAll` / `IBWait`
- [ ] 段间 GM 交接：写者 barrier/SyncAll 后再读（SIM 不掩盖）
- [ ] 单 `TPipe` 生命周期清晰：跨段勿悬挂未 Free 的 Que；勿循环内反复 Init 耗 event

### K6.4 UB / 资源

- [ ] SampleNTT XOF（672B）+ CBD PRF 与 L2 向量缓冲 **不静默覆写**
- [ ] L1 占位 MIX（AIC 空）与 L2 真 Cube 并存时，AIC 入口分支不误入空等 GATE
- [ ] `blockDim` / 单写者约定与 EN15 一致（禁默默改参绕过）

### K6.5 验收序

1. 人工 / `sync_audit`（见 SYNC_CHECKLIST）  
2. `bash run.sh -r cpu` → c max=0  
3. `SIM_DIRECT=1 bash run.sh -r sim` → c max=0；无 stray dump  
4. 写 FEEDBACK + 更新 GRAPH 证据行  

---

## K7 — 历史失败模式（本战役须回避）

| ID | 模式 | 现象 | 缓解 | 证据锚 |
|----|------|------|------|--------|
| F1 | **Wait 环内 SyncAll** | Host Stream 永不回 | SyncAll 只放顶层段边界（Prep 后） | D09 LAYOUT；工程 KB 硬禁 |
| F2 | **SoftSync / GM 忙等** | 假握手、SIM/NPU 挂或抖 | 只用硬件 CrossCore Set/Wait | D09 / toys 禁令 |
| F3 | **GATE 4/8 当主握手** | 与 cann-ntt L2 短表冲突；历史粘性挂相关 | 本战役禁 GATE；沿用 flag 1/2/3 | EN15 头注释；`D-NO-FORK-L18` |
| F4 | **Host mid Â→Âᵀ** | 中间态落 Host；违背 I/O Rule；曾当「2-launch 捷径」 | 设备换下标；中间态留 GM | C1/C2 纠偏 |
| F5 | **中间态 .bin 喂核**（e1/e2/μ…） | 假绿 / 非生产路径 | 仅 ek/m/r+LUT；设备 CBD+μ←m | EN15 I/O 整改 |
| F6 | **SetValue 镜像业务 GM** | CPU 绿、NPU 字节错 | UB+DataCopy；Prep 直读 H2D | D09；T26/T28 假绿史 |
| F7 | **8×launch 接线当交付** | launch 审计失败；外形非目标 | 新树少 launch；否决 EN13 形态 | low-launch PLAN |
| F8 | **半写共享表就握手** | 永不 Set 或错码 | `BLOCK_DIM=1` / 单写者写满 | MIX 反卡死 I4 |
| F9 | **仅 CPU 过就删 barrier** | SIM/NPU 脏读 | 先 SIM 绿再收窄 PIPE | engineering-notes §7 |
| F10 | **胖 MIX 无边界** | SIM 超时/挂；握手面失控 | Phase0↔L2 明确 SyncAll；预算停损 | EN07「禁融胖核」史；PLAN 45min |
| F11 | **sync_audit 假阳性当红线改绿核** | 误伤已验路径 | SYNC-03/05 薄封装先人工确认 | LR-KG-F1 / toys E17 |
| F12 | **AIV 1-launch 核抄进 cann-ntt** | 路线错位、假融合 | AIV 仅对照；禁止抄核 | PLAN H3 |

---

## K8 — D09 可复用步骤（映射到 Encrypt）

来源：`RB-D09-decrypt-1launch/{STATUS,LAYOUT}.md` + `LR-DC-F2/FEEDBACK.md`。

| # | D09 做法 | Encrypt H1 映射 | 可直接搬？ |
|---|----------|-----------------|------------|
| 1 | **独立新树**（不改 D08/T28/T29） | 复制 EN15→EN16；不改 EN15 | **是** |
| 2 | 单 Host launch + 审计 | `enc_fused_1` ×1 + `host_launch_count` | **是** |
| 3 | AIV0 Prep → **顶层 SyncAll** → Cube 段 | Phase0 SampleNTT+CBD → SyncAll → L2 | **是（段序）** |
| 4 | Flag ∈{1,3}；禁 SoftSync / 5·7 | L2 已用 1/2/3；**勿**改成 GATE 4/8 | **部分**（flag 表跟 L2，不跟 D09 字面） |
| 5 | Prep 直读 H2D；禁 ws SetValue 镜像 | ρ/r/m 经合法缓冲；Â/y/e 留设备 GM | **是（原则）** |
| 6 | sync_audit：无真红线；SYNC-12=顶层 SyncAll 合法；SYNC-05 可记遗留 | 融核前后各跑一次；对照 EN15 基线 | **是** |
| 7 | 先验 sync 形态 → cpu → sim →（他战役）NPU×30 | 本战役止于 SIM；NPU 另开 | **是（阶梯）**；NPU 本战役禁 |
| 8 | Magic / TRACE 段点 | 可选 TRACE；硬门禁仍是 launch+liboqs | 可选 |

**不可外推**：D09 Prep 是 unpack；Encrypt Phase0 含 **SampleNTT XOF + 多 nonce CBD**，UB/墙钟显著更重 → R4/R1 权重高于 Decrypt。

---

## K9 — sync_audit 红线摘要（样例归纳）

样例：`EN15-encrypt-2launch/sync_audit.json`、`LR-DC-F2`、`LR-KG-F1`、`LR-DP-F2`。

| 码 | 典型严重度 | 含义（战役用法） | 是否阻断融核？ |
|----|------------|------------------|---------------|
| **真红线** | （脚本「红线」类 / 死等配对断裂） | Wait 无可达 Set、非法 SoftSync、Wait 环内 SyncAll 等 | **是** → 改拓扑后再编 |
| SYNC-05 | 高 | WaitFlag PIPE 与后续首操 PIPE 不匹配 | 常为 **LightCube 薄封装假阳性**；人工确认后再动核 |
| SYNC-03 | 高（他树） | 「同侧」Set/Wait | 包装函数假阳性常见；SIM 可活则记候选 |
| SYNC-09 | 性能 | `PipeBarrier` 过粗/过多 | **不阻断**正确性；SIM 绿后再收 |
| SYNC-11 | 性能 | EnQue→DeQue 无计算（TQue 当 TBuf） | 不阻断 |
| SYNC-12 | 信息 | 顶层 SyncAll 合法提醒 | **期望出现**于 Prep 后 SyncAll |

细则清单 → [docs/SYNC_CHECKLIST.md](docs/SYNC_CHECKLIST.md)。
