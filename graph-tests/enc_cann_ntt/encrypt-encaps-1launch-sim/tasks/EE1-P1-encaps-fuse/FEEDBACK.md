# EE1-P1 · Encaps 1-launch 融合 · FEEDBACK

| 项 | 值 |
|----|----|
| 假说 | W2：EP06 Host FO + EN16 设备 `enc_fused_1` → Host launch=1 |
| 树 | `graph-tests/enc_cann_ntt/EP07-encaps-1launch/` |
| 状态 | **PASS** |
| 更新 | 2026-09-13 |

## 实现摘要

- 从 EP06 **完整复制**新树（未改 EP06 / EN15 / EN16 源）。
- 设备 Encrypt 换为 EN16 路径：`enc_fused_1` + `enc_prep_phase.hpp`（单 TPipe+TBuf）+ `enc_compute_phase.hpp`。
- Host FO 仍在 Host（H/G→K 写 `output/K.bin`；r 仅内存→H2D）；**不**为 FO 再 launch 设备核。
- `main`：CPU/SIM 均 **1×** `ICPU_RUN_KF` / `ACLRT_LAUNCH_KERNEL(enc_fused_1)`；`host_launch_count` 期望=1。
- 禁 GATE 4/8；Phase0 后 `SyncAll` 在 CrossCore Wait 环外（沿用 EN16）。

## 日志

| 模式 | 路径 |
|------|------|
| cpu | [`logs/ep07-cpu.log`](logs/ep07-cpu.log) |
| sim | [`logs/ep07-sim.log`](logs/ep07-sim.log) |

### 摘录

**cpu**

```
[EP07] host_launch_count=1 (expect 1)
[liboqs_kem_vs] PASS c max=0 (1568 bytes)
[liboqs_kem_vs] PASS K max=0 (32 bytes)
[EP07] HARD PASS c/K vs liboqs Encaps max=0
[SUCCESS] EP07-encaps-1launch (cpu) rounds=1/1 exit=0 + c/K≡liboqs max=0 + host_launch=1
```

**sim（SIM_DIRECT=1）**

```
[EP07] host_launch_count=1 (expect 1)
Model RUN TIME: 138369 ms
[INFO] Total tick: 985822
[liboqs_kem_vs] PASS c max=0 (1568 bytes)
[liboqs_kem_vs] PASS K max=0 (32 bytes)
[EP07] HARD PASS c/K vs liboqs Encaps max=0
[SUCCESS] EP07-encaps-1launch (sim) rounds=1/1 exit=0 + c/K≡liboqs max=0 + host_launch=1
```

## 结果

| 项 | 结果 |
|----|------|
| host_launch_count | **1**（cpu + sim；仅设备 Encrypt） |
| cpu c / K max | **0 / 0** |
| sim c / K max | **0 / 0** |
| hang | 无（sim wall≈139s / budget 1800s） |
| I/O Rule | 仅 ek_kem\|m + LUT；r 内存派生不落盘；无中间态 Host bin |
| GATE 4/8 | 未使用 |
| SyncAll 位置 | Phase0 后 + L2 段间；均在 Wait 环外 |
| Phase0 TPipe | 单 TPipe+TBuf（继承 EN16，避 CPU MIX SIGABRT） |

## 结论

**W2 PASS**：cann-ntt Encaps 设备侧 Host launch **2→1**，`c/K≡liboqs max=0`。

**战役强成功条件已满足**：Encrypt（EN16）+ Encaps（EP07）均 **1-launch SIM** 对拍绿。

### 更正（2026-09-13）
- 后续已将 FO(H/G)+DecodeEk 迁入设备 `enc_fused_1`；Host 不再跑 tiny_sha3/Decode。
- 生产 I/O：`ek_kem|m`+LUT → `c|K`；随机性名用 FIPS **`r`**（禁 `coins`）。
