# CLOSEOUT · cann-ntt Encrypt/Encaps 1-launch SIM

| 项 | 结果 |
|----|------|
| 日期 | 2026-09-13 |
| 结论 | **强成功（SIM）** |
| Encrypt | `EN16-encrypt-1launch`：Host launch=**1**，c≡liboqs max=0，SIM tick≈985821 |
| Encaps | `EP07-encaps-1launch`：Host launch=**1**，设备 FO+Decode+Encrypt，c/K≡liboqs max=0，SIM tick≈985822 |
| 假说 H1 | **成立**（L1 AIV 前缀 + SyncAll + L2 → 单 MIX） |
| 关键修复 | Phase0 单 TPipe+TBuf（避 CPU MIX 多 TPipe SIGABRT） |
| 未做 | NPU×30 防挂；lean msprof Σ（另战役） |

## 证据

- Encrypt：[tasks/EE1-E1-encrypt-fuse/FEEDBACK.md](tasks/EE1-E1-encrypt-fuse/FEEDBACK.md) · [EN16 Encrypt 1-launch SIM](bc-86cf4a93-3869-54db-aa5e-54e3f30b84da)
- Encaps：[tasks/EE1-P1-encaps-fuse/FEEDBACK.md](tasks/EE1-P1-encaps-fuse/FEEDBACK.md) · [EP07 Encaps 1-launch SIM](bc-90625180-8632-559e-9c9e-5bdd0fb26159)
- 知识：[KB.md](KB.md) · [GRAPH.md](GRAPH.md) · [docs/EXPERIENCE_MAP.md](docs/EXPERIENCE_MAP.md)

## 相对 2-launch 对照

| | EN15/EP06 | EN16/EP07 |
|--|-----------|-----------|
| Host launch | 2 | **1** |
| Encaps FO | Host（EP06） | **设备**（EP07） |
| SIM 正确性 | max=0 | max=0 |
| 中间态 Host bin | 无 | 无 |
| 随机性命名 | 历史混用 | FIPS **`r`**（禁 coins） |
