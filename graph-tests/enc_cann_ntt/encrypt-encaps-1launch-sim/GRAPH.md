# GRAPH · cann-ntt Encrypt/Encaps 1-launch

> 机读意图：节点=资产/假说/门禁；边=依赖、威胁、缓解或「证伪/支持」。  
> 更新规则：每刀 FEEDBACK 后改节点颜色语义；矛盾立 `OPENQ-*`。  
> 机读副本：[docs/rg-encrypt-encaps-1launch.yaml](docs/rg-encrypt-encaps-1launch.yaml)

## 图例

- `PASS` 实线绿意（文案标注）  
- `HYP` 假说  
- `RISK` 风险  
- `MIT` 缓解  
- `OPENQ` 未决矛盾  
- `BLOCK` 阻塞

```mermaid
flowchart TB
  subgraph Past["过往资产"]
    AIV1["AIV AE-E/AE-P\nHost launch=1 PASS"]
    EN13["EN13 8-launch 接线\n否决为交付"]
    EN15["EN15 Encrypt\nHost launch=2 PASS"]
    EP06["EP06 Encaps\nHost launch=2 PASS"]
    D09["RB-D09 Decrypt\nHost launch=1 PASS_NPU×30"]
    LOW["encrypt-encaps-low-launch\n锁定 cann-ntt=2 交付"]
    EKB["ascendc-engineering-kb\n默认 prep∥MIX 分 launch"]
  end

  subgraph Hyp["本战役假说"]
    H1["H1: L1 AIV 前缀 + SyncAll + L2\n→ 单 MIX / 单 Host launch"]
    H2["H2: 双 kernel 同 stream 无 mid-sync\n(非成功定义)"]
  end

  subgraph Work["本战役产物"]
    EN16["EN16-encrypt-1launch"]
    EP07["EP07-encaps-1launch"]
    GATE["门禁: launch==1 ∧ liboqs max=0\n∧ I/O Rule ∧ 禁 GATE4/8"]
  end

  subgraph Risks["已知风险"]
    R1["R1: SampleNTT 融 MIX 曾明确未采用"]
    R2["R2: UB/TPipe 跨段寿命"]
    R3["R3: SyncAll 误入 Wait 环"]
    R4["R4: 核胖 → SIM hang/超时"]
    R5["R5: Host mid Âᵀ / 中间态.bin 回潮"]
    R6["R6: sync_audit 假阳性误改绿核"]
    R7["R7: 破工程 KB 默认分 launch 无证据升格"]
  end

  subgraph Mits["缓解"]
    M1["M1: 独立新树 + 段序抄 D09"]
    M2["M2: SyncAll 仅 Phase0 后顶层"]
    M3["M3: flag 仅 L2 的 1/2/3；禁 SoftSync/GATE/5·7"]
    M4["M4: 设备换下标≡Âᵀ；I/O 仅 ek/m/r+LUT"]
    M5["M5: sync_audit 前后对照 + 人工确认 SYNC-03/05"]
    M6["M6: cpu→SIM 阶梯；45min 停损；禁 NPU 本战役"]
    M7["M7: AIV 核只对照不抄进 cann-ntt"]
  end

  subgraph OpenQ["未决"]
    O1["OPENQ-1: 工程 KB 默认分 launch\nvs H1/D09 融核破例边界？"]
    O2["OPENQ-2: Encrypt Phase0 比 D09 Prep 重\nSIM 墙钟/UB 是否仍可接受？"]
    O3["OPENQ-3: L2 flag 含 2 与 D09 仅 1/3\n融核后握手面是否膨胀？"]
  end

  EN13 -->|否决| LOW
  LOW --> EN15
  LOW --> EP06
  AIV1 -.对照.-> H1
  D09 -->|范式: Prep后SyncAll再Cube| H1
  EN15 --> H1
  EKB -.->|默认反对无证据融合| H1
  H1 --> EN16
  EN16 --> GATE
  EN16 -->|E3 PASS| EP07
  EP06 --> EP07
  EP07 --> GATE
  H2 -.仅H1证伪后.-> EN15

  R1 --> H1
  R2 --> EN16
  R3 --> EN16
  R4 --> EN16
  R5 --> EN16
  R6 --> EN16
  R7 --> H1

  M1 -->|缓解| R7
  M1 -->|缓解| R1
  M2 -->|缓解| R3
  M3 -->|缓解| R3
  M4 -->|缓解| R5
  M5 -->|缓解| R6
  M6 -->|缓解| R4
  M7 -->|缓解| R1
  M2 -->|缓解| R1

  O1 -.-> H1
  O1 -.-> EKB
  O1 -.-> D09
  O2 -.-> R4
  O2 -.-> R1
  O3 -.-> M3
```

## 因果链（短）

1. **历史为何是 2**：交付战役曾把 prep 与 compute 拆开，规避胖 MIX + 非法 GATE。  
2. **现已固定为 1**：H1 成立 — L1 AIV 前缀 + SyncAll + L2 单 MIX；EP07 设备 FO 同 launch。  
3. **Encaps**：设备 FO+Decode+Encrypt 单 launch；Host 仅 `ek_kem|m` I/O。  
4. **双版本**：cann-ntt=EN16/EP07；AIV=AE-E/AE-P。  
5. **OPENQ-1**：工程 KB 默认分 launch 句是否升格 — 仍 OPEN（交付已破例实证）。

## 风险 → 缓解（表）

| 风险 | 缓解边 | 证伪信号 |
|------|--------|----------|
| R1 SampleNTT 入 MIX | M1 新树试融；M2 段边界；M7 不抄 AIV | SIM hang / c≠0 可复现 ≥2 |
| R2 UB/TPipe 跨段 | 分段 Init/Free；对照 EN15 缓冲上限 | cpu 错或 sim 脏读 |
| R3 SyncAll∈Wait 环 | M2+M3；Checklist 搜 Wait 块 | sync 红线或 Stream 不回 |
| R4 核胖 | M6 预算；先 cpu 再 sim | timeout 124 / 无进展停损 |
| R5 I/O 回潮 | M4；main 禁中间 .bin | launch 外又见 mid-H2D |
| R6 审计假阳性 | M5 对照 EN15/D09 已知 SYNC-05 | 误改后回归红 |
| R7 无证据破默认 | 仅 SIM/NPU 战役；成功后再议升格决策 | 把「试过」写成「新默认」 |

## 证据挂载（随刀填写）

| 节点 | 证据路径 | 结果 |
|------|----------|------|
| EN15 | low-launch / EN15 STATUS；C1 FEEDBACK | PASS launch=2（历史） |
| EP06 | C2 FEEDBACK | PASS launch=2（历史） |
| D09 | `dec_related/RB-D09-…/STATUS`；LR-DC-F2 | PASS_NPU×30 |
| EN16 | EE1-E1 FEEDBACK + NPU report | **★固定** launch=1；SIM max=0；NPU×30 hang=0；E2E≈573.8 µs |
| EP07 | EE1-P1 FEEDBACK + NPU report | **★固定** launch=1；SIM max=0；NPU×30 hang=0；E2E≈606.3 µs |
| AIV1 | aiv-kem-vector-sim AE-E/AE-P | **★固定·并列** SIM 全 AscendC |
| OPENQ-1 | 本 GRAPH + engineering-kb §2 | **OPEN**（交付破例已实证；升格默认句仍待） |
| OPENQ-2 | E3/P1 SIM 墙钟/tick | **缓解**：EN16/EP07 均远低于预算 |
| OPENQ-3 | EN16 sync_audit vs EN15 | **OPEN** |
