# AE-E-encrypt · STATUS

> 日期：2026-09-14  
> 结论：**AE-E2 PASS（全 AscendC）**— cpu + `SIM_DIRECT=1` sim；`c`≡liboqs max=0  
> 输入契约：Host 仅 `ek_pke|m|r` + NTT 表（FIPS 203 Alg.14）；Â/t̂/y/e/ŷ 为设备写 workspace  
> **I/O 对齐（2026-09-14）**：生产路径文件名 `r.bin`（禁 `coins.bin`）；与 cann-ntt `EN16` / INDEX 一致

## 1. 目标 / 边界

| 项 | 内容 |
|----|------|
| 参数 | ML-KEM-1024（k=4,du=11,dv=5,η=2） |
| 形态 | `KERNEL_TYPE_AIV_ONLY`，blockDim=1，**单 launch** |
| 禁令 | 无 Cube / CrossCore；未抄 frozen |
| **DEVICE_FULL** | CBD + SampleNTT×16 + ByteDecode₁₂ + NTT/matvec/INTT/pack 均在设备 |
| 权威 | `liboqs_pke_ref`；接线前 host `golden_encrypt`≡liboqs（不喂核） |
| Host I/O | IN `ek_pke[1568]\|m[32]\|r[32]`+LUT；OUT `c[1568]` |

## 2. 积木

| 能力 | 实现 |
|------|------|
| CBD | SHAKE256(r‖nonce)+Alg.8 η=2 → y/e₁/e₂ |
| SampleNTT | SHAKE128(ρ‖j‖p)+Alg.7 rej ×16 → Â |
| ByteDecode₁₂ | shared `poly_byte_decode12_scalar_gm` ×4 → t̂ |
| 正向 NTT | AV01 Gather 蝶形 ×4 poly 同 launch 串行 |
| INTT | 逆根 + 逆置换 + CT 逆蝶形（×2^{-1}/层） |
| matvec/dot | Alg.11 偶奇 Gather + Vec Mul/Add |
| pack | Compress₁₁/₅ + ByteEncode |

## 3. 验收

```bash
bash run.sh -r cpu -v Ascend910B4
SIM_DIRECT=1 bash run.sh -r sim -v Ascend910B4
```

| 模式 | exit | max diff | tick / wall |
|------|------|----------|-------------|
| CPU | 0 | **c max=0** | wall≈2.2s（2026-09-14 I/O 对齐重验） |
| SIM | 0 | **c max=0** | **Total tick = 1885283**；wall≈357s（2026-09-14） |

日志：`/opt/cursor/artifacts/ae-e-r-rename-{cpu,sim}.log`  
Host launch 审计：`ACLRT_LAUNCH_KERNEL` ×**1**（`main.cpp`）；反馈见 `graph-tests/history/encrypt-encaps-low-launch/tasks/A1-aiv-encrypt/FEEDBACK.md`

## 4. sync_audit

```bash
python3 thirdparty/cannbot-skills/ops/ascendc-sync-audit/scripts/sync_audit.py aiv_encrypt.cpp
```

- 历史红线 0；本刀未改 NTT/Sync 骨架（仅前置采样 / I/O 命名 r）

## 5. 已关闭残差

- ~~设备 SampleNTT / ByteDecode / CBD~~ → **已完成**
- ~~Host 生产路径 `coins.bin`~~ → **已改为 `r.bin`（2026-09-14 I/O 对齐）**
