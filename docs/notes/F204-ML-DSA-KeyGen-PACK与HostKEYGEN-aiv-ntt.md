# F204 ML-DSA KeyGen 收束（PACK + Host KEYGEN · aiv-ntt）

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

## 诚实边界

| 已证 | 未做 |
|------|------|
| Host ExpandS / PACK / KeyGen_internal | 设备 AscendC 整包 KeyGen + SIM |
| `C-DSA-AIV-NTT` 设备 NTT | KeyGen 设备编排 launch |

设备全链属后续 MicroFill；本 T Host 探针链 `M_probe=∅`。
