# SYNC_CHECKLIST · cann-ntt Encrypt/Encaps 1-launch

> 用途：融核前后人工 / `sync_audit` 对照。  
> 样例来源：`enc_cann_ntt/EN15-encrypt-2launch/sync_audit.json`、`launch-reduce-ops/tasks/LR-DC-F2|LR-KG-F1|LR-DP-F2/logs/sync_audit.json`。  
> 工程不变量：[docs/notes/ascendc-engineering-kb.md](../../../../docs/notes/ascendc-engineering-kb.md) · Skill：`ascendc-engineering-notes` §6–7。

## 0. 何时跑

| 时机 | 动作 |
|------|------|
| 复制出 EN16 后、大改同步前 | 对 **EN15 基线**留一份 audit（或引用已有 json） |
| `enc_fused_1` 初版可编译后 | 对 **EN16** 跑 audit / 本清单人工扫 |
| cpu 绿、上 SIM 前 | 再扫一遍 Wait/SyncAll/SoftSync |
| FEEDBACK 结案 | 粘贴 findings 摘要；区分红线 vs 性能 vs 假阳性 |

能跑 `sync_audit.py`（或战役惯用入口）则跑；否则只做 §2–§3 人工项。

## 1. 严重度怎么读（红线摘要）

| 档 | 典型码 | 战役处理 |
|----|--------|----------|
| **真红线 / 死等** | 配对断裂、Wait 环内 SyncAll、SoftSync、非法 flag | **阻断**：改拓扑；禁止「先 SIM 碰运气」 |
| **高（常假阳性）** | SYNC-05（Wait PIPE≠后续首操 PIPE）；他树 SYNC-03「同侧」 | **人工确认**：对照 D09/EN15/LR-KG-F1「薄封装」结论；**禁止**无证据改绿核 |
| **性能** | SYNC-09（Barrier 粗/多）、SYNC-11（TQue 当 TBuf） | **不阻断**正确性；SIM 绿后再收 |
| **信息** | SYNC-12（顶层 SyncAll 合法） | Prep 后 SyncAll **期望**见到；记「合法用法」 |

### 1.1 样例基线（勿当回归目标抄数字）

| 树 | 典型 findings | 备注 |
|----|---------------|------|
| EN15 | 大量 SYNC-09 + SYNC-11；**无** SYNC-05 | 2-launch 积木；性能提示可残留 |
| D09 / LR-DC-F2 | SYNC-05×1 + SYNC-09×N + SYNC-12×1；FEEDBACK：**无红线** | SYNC-05 记遗留假阳性候选 |
| LR-KG-F1 | 同型 SYNC-05 + SYNC-09 | 明确写「薄封装假阳性」 |

## 2. 人工红线 Checklist（融核必勾）

### 2.1 CrossCore / SyncAll

- [ ] 全文无 SoftSync / GM 自旋握手  
- [ ] 无 flag **5 / 7**  
- [ ] 无 GATE **4 / 8** 作主握手（本战役锁定）  
- [ ] 每个 `CrossCoreWaitFlag(f)` 能指出**同 launch 必达**的 `Set(f)` 生产者  
- [ ] AIC（或 Wait 侧）在 Wait 之后、Set 之前的路径上 **无** `SyncAll` / `IBWait`  
- [ ] 存在的 `SyncAll` 仅在 **顶层段边界**（H1：Phase0 结束后、L2 CrossCore 开始前）  
- [ ] 多 AIV 时：不会「半写 Â/表」就进入依赖满表的握手（单写者 / `BLOCK_DIM` 与 EN15 一致）

### 2.2 段序（H1）

- [ ] Phase0：AIV 完成 SampleNTT+CBD 写出 GM  
- [ ] Phase0b：`SyncAll`（ALL）  
- [ ] Phase1+：现 L2；flag 集 ⊆ EN15 L2 已验证  
- [ ] AIC 在 Phase0 **不**误入真 Cube Wait（L1 占位「立即 return」语义保留或显式分支）

### 2.3 PIPE / 搬运（正确性优先）

- [ ] 跨 PIPE 写读有 `PipeBarrier` 或 Que 隐式同步（勿赌 CPU 顺序）  
- [ ] 业务写出经 UB+`DataCopy`；无 `GlobalTensor::SetValue` 镜像关键路径  
- [ ] Âᵀ：设备换下标；无 Host 转置回灌  

### 2.4 Host / I/O

- [ ] `ACLRT_LAUNCH_KERNEL` 计数门禁 == 1（SIM 路径）  
- [ ] 无计算期 D2H→再 H2D  
- [ ] 输入仅算法 + LUT  

## 3. 假阳性处理规程

1. 记录 code + file:line + message。  
2. 查是否落在 **包装函数**（`CrossSet`/`LightCube`/`FsmSet`）内被静态误判。  
3. 对照已绿树同型 finding（D09 SYNC-05、toys SYNC-03）。  
4. 若 SIM 已证明配对可活 → FEEDBACK 标「假阳性候选」，**保持核不动**。  
5. 若无法对照且存在真死等可能 → 当红线处理。

**禁止**：把 SYNC-09/11 清零当作本战役出口；把「audit 干净」代替 liboqs 对拍。

## 4. 融核前后对照表（填空）

| 项 | EN15（基线） | EN16（融核） | 判定 |
|----|--------------|--------------|------|
| 真红线数 | | | 不得增加 |
| SYNC-05 | | | 新增强制人工 |
| SYNC-12（顶层 SyncAll） | 或无（分 launch） | 期望 ≥1 | Phase0 后应有 |
| SoftSync / GATE4·8 / flag5·7 | 0 | 0 | 硬门禁 |
| host_launch_count | 2 | 1 | 硬门禁 |
| c vs liboqs | max=0 | max=0 | 硬门禁 |

## 5. 与 D09 对齐的最短口令

```
独立新树 → Prep(AIV) → SyncAll(Wait环外) → Cube/MIX(短flag)
禁 SoftSync · 禁 5/7 · 本战役禁 GATE4/8
先验 sync → cpu → SIM →（他战役）NPU×N
```
