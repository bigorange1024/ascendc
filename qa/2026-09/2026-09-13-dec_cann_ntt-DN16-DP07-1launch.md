# 2026-09-13 · dec_cann_ntt DN16/DP07 1-launch SIM 过夜

关键字：**DN16** · **DP07** · cann-ntt Decrypt/Decaps · Host launch=1 · 设备 FO · liboqs max=0 · 仅 cpu/SIM

## 结论

| 刀 | 路径 | CPU | SIM | 备注 |
|----|------|-----|-----|------|
| DN16 Alg.15 | `graph-tests/dec_cann_ntt/DN16-decrypt-1launch/` | PASS `m` max=0 | PASS wall≈95s | `dk_pke\|c`→`m`；flag 1/3；SyncAll Wait 环外 |
| DP07 Alg.21 | `graph-tests/dec_cann_ntt/DP07-decaps-1launch/` | PASS `K` max=0 | PASS wall≈416.7s tick=1746262 | `dk_kem\|c`→`K`；Decrypt→G→ReEnc→FO 单核；禁 Host mid H/G |

## 拓扑要点

- DN16：RB-D09 反卡死定式迁入；FIPS 命名 `dk_pke`/`c`/`m`；轻量 Cube 握手 + 标量 NTT/INTT。
- DP07：DN16 Decrypt 段（flag 1/3）+ EP07 ReEnc 砖（flag 1/2/3）+ 设备 G(m'‖h)/FO 尾（J=Shake256）；段间 SyncAll；禁 SoftSync/5/7。
- 权威：`scripts/liboqs_pke_ref` / `liboqs_kem_ref`；本战役禁 `-r npu`。

## 未做 / 非阻塞

- NPU×30（需另授权）。
- 拒绝路径 Decaps（合法 `c` 路径已绿）。
- 未 push（用户指令）。
