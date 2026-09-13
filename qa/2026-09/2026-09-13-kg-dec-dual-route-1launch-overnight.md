# 2026-09-13 · KeyGen/Decrypt/Decaps 双路线 1-launch 过夜战役

## 目标

重写 PKE KeyGen / KEM KeyGen / Decrypt / Decaps，每算子 **cann-ntt + aiv-ntt** 各一刀；Host launch=1；反卡死；算法命名 I/O；启动时输入齐；**仅 cpu/SIM**（不上 NPU）。

## 矩阵（截至 AD-P SIM 收口前）

| 算子 | cann-ntt | aiv-ntt |
|------|----------|---------|
| Alg.13 PKE KeyGen | KG16 **PASS** tick=1053934 | AK-G **PASS** tick=1276042 |
| Alg.19 KEM KeyGen | KK07 **PASS** tick=1222309 | AK-K **PASS** tick=1358318 |
| Alg.15 Decrypt | DN16 **PASS** tick=624698 | AD-D **PASS** tick=456623 |
| Alg.21 Decaps | DP07 **PASS** tick=1746262 | AD-P cpu **PASS** / SIM RUNNING |

## 硬门槛落实

- 禁 SoftSync；cann-ntt CrossCore 用已验证 flag；SyncAll 在 Wait 环外  
- 全设备算法；禁止 Host 中途搬中间态同步  
- 对拍 `scripts/liboqs_*_ref`，max abs=0  
- 证据板：`/opt/cursor/artifacts/kg-dec-1launch-overnight/BOARD.md`

## 未做

- NPU 实机（用户明确暂不开服务器）  
- 旧 `kg_related` / `dec_related` 迁 `history/`（等双路线完全固定后再迁）
