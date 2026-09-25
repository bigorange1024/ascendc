# F204 ML-DSA KeyGen 收束（PACK + Host/Device KEYGEN · aiv-ntt）

**日期**：2026-09-25  
**CT**：`T-MLDSA-87-KEYGEN` · `route=aiv-ntt` · retrospective

## PACK（`C-DSA-PACK-KEY`）

- 共享库 `library/shared/f204_pack_key/`
- 探针 `probe-f204-aiv-ntt-pack-key/`：η/t0/t1 与 pk/sk 往返

## KEYGEN Host（`C-DSA87-KEYGEN`）

- 探针 `probe-f204-aiv-ntt-keygen-host/`：`KeyGen_internal(ξ)`  
- golden：NIST ACVP `ML-DSA-keyGen-FIPS204` · **ML-DSA-87 ×25**  
- 交叉：ACVP 密钥经 `f204_pack_key` unpack→pack 字节不变  
- vendor：pqcrystals mldsa-87 Host 孪生 + tiny_sha3（自包含）

## KEYGEN Device（可选 P1 · 标量 bring-up）

- 探针 `probe-f204-aiv-ntt-keygen-device/`：**1-launch AIV_ONLY**  
- 实现：设备 SHAKE + **标量** NTT（非 Gather aiv-ntt 性能终态）  
- golden：ACVP ML-DSA-87 tc0  
- **CPU+SIM PASS**；SIM Total tick **4798114**（Ascend910B4 SIM_DIRECT）  
- 对照：KEM-1024 aiv KeyGen SIM ≈1.36M → 本测 ≈3.5×（与 liboqs DSA/KEM 墙钟比同量级，非终态）

## 诚实边界

| 已证 | 未做 |
|------|------|
| Host ExpandS / PACK / KeyGen_internal | Gather aiv-ntt 编排进 KeyGen（压 tick） |
| 设备标量整包 KeyGen + SIM tick | NPU 真机 KeyGen |
| `C-DSA-AIV-NTT` 单 poly NTT | KeyGen 内嵌向量 NTT |

本 T Host 探针链 `M_probe=∅`；设备标量属可选证据，不催升 Γ。
