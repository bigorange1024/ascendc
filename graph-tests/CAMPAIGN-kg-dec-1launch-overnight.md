# Overnight campaign · KeyGen / Decrypt / Decaps · dual-route 1-launch

> **窗口**：2026-09-13 夜（用户休眠 ≈6h；**禁止空等用户**；**仅 SIM/cpu**，不上 NPU）  
> **目标**：每个算子各一条 **cann-ntt** 与 **aiv-ntt**，单用例、尽量 **Host launch=1**，SIM 对拍 liboqs。

## FIXED 模板（只对照契约，禁整段抄错实现）

| 线 | Encrypt | Encaps |
|----|---------|--------|
| cann-ntt | `graph-tests/enc_cann_ntt/EN16-encrypt-1launch/` | `graph-tests/enc_cann_ntt/EP07-encaps-1launch/` |
| aiv-ntt | `graph-tests/aiv-kem-vector-sim/AE-E-encrypt/` | `graph-tests/aiv-kem-vector-sim/AE-P-encaps/` |

REFERENCE（可对照积木/握手，**禁止**当 1-launch 终态模板照搬多 launch mid-sync）：

- `graph-tests/history/kg_related/RB-K0*`（旧 KeyGen；K04 故意 3-launch）
- `graph-tests/history/dec_related/RB-D09-decrypt-1launch/`（Decrypt 1-launch 反卡死定式可用）

## 交付目录

| 算子 | FIPS | cann-ntt | aiv-ntt |
|------|------|----------|---------|
| PKE KeyGen | Alg.13 | `kg_cann_ntt/KG16-pke-keygen-1launch/` | `aiv-kem-vector-sim/AK-G-pke-keygen/` |
| KEM KeyGen | Alg.16 KeyGen_internal | `kg_cann_ntt/KK07-kem-keygen-1launch/` | `aiv-kem-vector-sim/AK-K-kem-keygen/` |
| Decrypt | Alg.15 | `dec_cann_ntt/DN16-decrypt-1launch/` | `aiv-kem-vector-sim/AD-D-decrypt/` |
| Decaps | Alg.18 Decaps_internal | `dec_cann_ntt/DP07-decaps-1launch/` | `aiv-kem-vector-sim/AD-P-decaps/` |

## 硬门槛（写进每个 STATUS）

1. **反卡死**：禁 SoftSync；CrossCore 仅已验证 flag（Decrypt/NTT 用 1/3；禁 5/7）；`SyncAll` 不得落在 CrossCore Wait 环内；禁 Host mid-sync 当设备同步。  
2. **全设备算法**：采样 / SHAKE / NTT / 编解码 / FO 均在设备；Host 只 H2D 启动输入 + D2H 最终输出 + LUT。  
3. **启动时输入齐**：禁止中途再喂中间量；禁止把 Â/ŝ/ê/t̂ 等中间态搬出设备再同步。  
4. **命名**：与 FIPS203 / 本仓 EN16·EP07 一致（`d,z,ρ,σ,ŝ,ê,t̂,ek,dk,c,m,K,r,…`）。  
5. **1 launch**：`ACLRT_LAUNCH_KERNEL` 计数 = 1（cpu 孪生同构）。  
6. **对拍**：`scripts/liboqs_pke_ref` / `scripts/liboqs_kem_ref`；max abs diff = 0。  
7. **SIM**：`SIM_DIRECT=1 bash run.sh -r sim -v Ascend910B4`（或案例等价脚本）PASS。

## 参数

ML-KEM-1024：`k=4,n=256,q=3329,η1=η2=2,du=11,dv=5`；`ek_pke=1568,dk_pke=1536,ek_kem=1568,dk_kem=3168,c=1568,m=32,K=32`。

## 进度板

> 审计收口：2026-09-13；**8/8** cpu+`SIM_DIRECT=1` **PASS**（NPU 未跑）。  
> 板副本：`/opt/cursor/artifacts/kg-dec-1launch-overnight/BOARD.md`

| 刀 | 目录 | CPU | SIM | 备注 |
|----|------|-----|-----|------|
| KG16 | `kg_cann_ntt/KG16-pke-keygen-1launch/` | **PASS** max=0 | **PASS** tick=1026132 · wall≈165s | Alg.13；IN `d[32]`；launch=1 · **FIXED** |
| KK07 | `kg_cann_ntt/KK07-kem-keygen-1launch/` | **PASS** max=0 | **PASS** tick=1207411 · wall≈230s | Alg.16；IN `d‖z`；launch=1 · **FIXED** |
| DN16 | `dec_cann_ntt/DN16-decrypt-1launch/` | **PASS** max=0 | **PASS** tick=624698 · wall≈95s | Alg.15；launch=1 · **FIXED** |
| DP07 | `dec_cann_ntt/DP07-decaps-1launch/` | **PASS** max=0 | **PASS** tick=1746262 · wall≈417s | Alg.18；设备 FO；launch=1 · **FIXED** |
| AK-G | `aiv-kem-vector-sim/AK-G-pke-keygen/` | **PASS** max=0 | **PASS** tick=1276261 · wall≈220s | Alg.13 · **FIXED** |
| AK-K | `aiv-kem-vector-sim/AK-K-kem-keygen/` | **PASS** max=0 | **PASS** tick=1358318 · wall≈289s | Alg.16 · **FIXED** |
| AD-D | `aiv-kem-vector-sim/AD-D-decrypt/` | **PASS** max=0 | **PASS** tick=456623 · wall≈101s | Alg.15 · **FIXED** |
| AD-P | `aiv-kem-vector-sim/AD-P-decaps/` | **PASS** max=0 | **PASS** tick=2511344 · wall≈519s | Alg.18 · **FIXED** |

总览：`graph-tests/INDEX.md` · `aiv-kem-vector-sim/INDEX.md`。
