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

## KEYGEN Device（Gather aiv-ntt）

- 探针 `probe-f204-aiv-ntt-keygen-device/`：**1-launch AIV_ONLY** · 默认 `KEYGEN_MEM=gm`  
- 实现：设备 SHAKE + **Gather** NTT/INTT（`C-DSA-AIV-NTT` / `C-DSA-AIV-INTT`；**非标量主路径**）  
- golden：ACVP ML-DSA-87 tc0  
- 历史对照：标量 bring-up SIM tick **4850517**（2026-09-25）；Gather 重测见 STATUS  
- cannbot：`npu-arch` + `api-buffer` / `api-datacopy`  

## 诚实边界

| 已证 | 未做 |
|------|------|
| Host ExpandS / PACK / KeyGen_internal | NPU 真机 KeyGen Σus |
| 设备 Gather NTT/INTT 整包 KeyGen | 真 UB 零 GM + Gather 合并 pipe |
| `C-DSA-AIV-NTT` / `C-DSA-AIV-INTT` 嵌 KeyGen | 点积向量化 |

本 T Host 探针链 `M_probe=∅`；设备证据不催升 Γ。
