# EE1-E1 · Encrypt 1-launch 融合 · FEEDBACK

| 项 | 值 |
|----|----|
| 假说 | H1（L1 AIV 前缀 + SyncAll + L2 → 单 Host launch） |
| 树 | `graph-tests/enc_cann_ntt/EN16-encrypt-1launch/` |
| 状态 | **PASS** |
| 更新 | 2026-09-13 |

## 实现摘要

- 从 EN15 **完整复制**新树（未改 EN15）。
- 单核 `enc_fused_1`：
  - Phase0 AIV0：`EncPrepPhaseBody`（SampleNTT+CBD；单 TPipe + TBuf，避 MIX CPU 多 TPipe event 残留）
  - `AscendC::SyncAll()`（CrossCore Wait 环外）
  - Phase1+：`EncComputeL2Body`（原 L2；flag∈{1,2,3}；禁 GATE 4/8）
- `main`：CPU/`SIM` 均 **1×** `ICPU_RUN_KF` / `ACLRT_LAUNCH_KERNEL`；`host_launch_count` 期望=1。

## 日志

| 模式 | 路径 |
|------|------|
| cpu | [`logs/en16-cpu.log`](logs/en16-cpu.log) |
| sim | [`logs/en16-sim.log`](logs/en16-sim.log) |

### 摘录

**cpu**

```
[EN16] host_launch_count=1 (expect 1)
[liboqs_vs_asc] PASS c.bin max=0 (1568 bytes)
[c] HARD PASS max=0
[SUCCESS] EN16-encrypt-1launch (cpu) rounds=1/1 exit=0 + c≡liboqs max=0 + host_launch=1
```

**sim（SIM_DIRECT=1）**

```
[EN16] host_launch_count=1 (expect 1)
Model RUN TIME: 181853 ms
[INFO] Total tick: 985821
[liboqs_vs_asc] PASS c.bin max=0 (1568 bytes)
[c] HARD PASS max=0
[SUCCESS] EN16-encrypt-1launch (sim) rounds=1/1 exit=0 + c≡liboqs max=0 + host_launch=1
```

## 结果

| 项 | 结果 |
|----|------|
| host_launch_count | **1**（cpu + sim） |
| cpu c max | **0** |
| sim c max | **0** |
| hang | 无（sim wall≈182s / budget 1800s） |
| I/O Rule | 仅 ek/m/r+LUT；无中间态 Host bin |
| GATE 4/8 | 未使用 |
| SyncAll 位置 | Phase0 后 + L2 段间；均在 Wait 环外 |

## 迭代笔记（失败→修复）

1. 初版 Phase0 沿用 EN15「SampleNTT 一块 TPipe + CBD 多块 TPipe」→ **CPU MIX** 上 `FreeTensor` 双 `SetFlag` SIGABRT。
2. 改为 Phase0 **单 TPipe + TBuf 为主**（对齐 D09 Prep）后 cpu/sim 双绿。

## 结论

**H1 成立（SIM 强成功半程）**：cann-ntt Encrypt Host launch **2→1**，`c≡liboqs max=0`。

**建议启动 Encaps EP07**（复制 EP06 → `EP07-encaps-1launch`，设备 Encrypt 换 EN16 核；Host FO 不变）。

### 更正（2026-09-13）
- DecodeEk 已在设备 Phase0；Host 仅 `ek_pke|m|r`+LUT。
- 命名：Encrypt 随机性为 FIPS **`r`**（禁 `coins`）。
