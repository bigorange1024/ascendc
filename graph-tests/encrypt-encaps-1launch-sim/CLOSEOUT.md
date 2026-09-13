# CLOSEOUT · cann-ntt Encrypt/Encaps 1-launch（固定交付）

| 项 | 结果 |
|----|------|
| 日期 | 2026-09-13 |
| 结论 | **★固定 · cann-ntt 线交付形态** |
| Encrypt | `EN16-encrypt-1launch`：Host launch=**1**，c≡liboqs max=0，SIM tick≈985821 |
| Encaps | `EP07-encaps-1launch`：Host launch=**1**，设备 FO+Decode+Encrypt，c/K≡liboqs max=0，SIM tick≈985822 |
| 假说 H1 | **成立**（L1 AIV 前缀 + SyncAll + L2 → 单 MIX） |
| 关键修复 | Phase0 单 TPipe+TBuf（避 CPU MIX 多 TPipe SIGABRT）；命名统一 FIPS `r` |
| NPU×30 | Encrypt/Encaps：**pass=30 hang=0 fail=0**（910B3 / davinci6） |
| lean E2E | Encrypt **573.752 µs**；Encaps **606.332 µs**（Σ Task Duration） |
| 并列版本 | AIV NTT：`AE-E` / `AE-P`（SIM；NPU 另授权） |

## 证据

- Encrypt：[tasks/EE1-E1-encrypt-fuse/FEEDBACK.md](tasks/EE1-E1-encrypt-fuse/FEEDBACK.md)
- Encaps：[tasks/EE1-P1-encaps-fuse/FEEDBACK.md](tasks/EE1-P1-encaps-fuse/FEEDBACK.md)
- NPU：`/opt/cursor/artifacts/1launch_npu_report_20260914/`
- 知识：[KB.md](KB.md) · [GRAPH.md](GRAPH.md) · [docs/EXPERIENCE_MAP.md](docs/EXPERIENCE_MAP.md)

## 相对 2-launch 对照

| | EN15/EP06（历史） | EN16/EP07（固定） |
|--|-------------------|-------------------|
| Host launch | 2 | **1** |
| Encaps FO | Host（EP06） | **设备**（EP07） |
| SIM 正确性 | max=0 | max=0 |
| NPU×30 | 未作为交付锁 | **hang=0** |
| 中间态 Host bin | 无 | 无 |
| 随机性命名 | 历史混用 | FIPS **`r`** |
