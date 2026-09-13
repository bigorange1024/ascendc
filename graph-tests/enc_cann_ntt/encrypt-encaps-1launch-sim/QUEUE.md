# QUEUE · cann-ntt 1-launch SIM

| 序 | 刀 | 状态 | Owner | 备注 |
|----|----|------|-------|------|
| W0 | 基线 EN15/EP06 launch=2 | **DONE** | main | |
| E0–E3 | EN16 Encrypt 1-launch | **PASS** | [EN16 Encrypt 1-launch SIM](bc-86cf4a93-3869-54db-aa5e-54e3f30b84da) | launch=1；c max=0；tick≈985821 |
| K0 | KB/GRAPH | **DONE** | [1-launch KB图谱补全](bc-660e5389-8470-5364-9ae0-811abe1881d0) | |
| P0–P1 | EP07 Encaps 1-launch | **PASS** | [EP07 Encaps 1-launch SIM](bc-90625180-8632-559e-9c9e-5bdd0fb26159) | launch=1；c/K max=0；tick≈985822 |
| Z0 | 战役收口 | **DONE** | main | 强成功 |

## 活状态

- **强成功（2026-09-13）**：Encrypt EN16 + Encaps EP07 均 **Host launch=1**，cpu+SIM ≡ liboqs max=0。
- FEEDBACK：`tasks/EE1-E1-encrypt-fuse/` · `tasks/EE1-P1-encaps-fuse/`
- NPU×30 / lean msprof：**未做**（本战役仅 SIM）；另开刀。
