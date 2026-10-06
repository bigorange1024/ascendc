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

## KEYGEN stable/incubating · MULTI_INST NPU（2026-09-30）

- 交付树：`examples/{stable,incubating}/…/mldsa-*-keygen-aiv-ntt-87/`（`MULTI_INST`→`blockDim`）  
- **坑**：多 AIV 下标量写 pk 丢 32B（`sk` 仍对）→ `pkLocal` + `CopyWordsToGm`（MTE3）  
- **绿**：mi=1/2/40 ×双树；stable ΣTD **2138.7 / 2151.9 µs** → **468 / 18588** ops/s  
- 台账：`docs/history/notes/qa-active-metrics-summary-2026-10.md` **B3a** · 评审：`T-MLDSA-87-KEYGEN-Probe-STABLE-MULTI-INST-NPU-20260930.md`

## KEYGEN / Verify · MULTI_INST SIM 同族复发（2026-10-02）

- **推广结论**：标量 `__gm__ uint8` 写是系统性风险类——修 pk 后 sk / Verify `ok` 仍可丢整颗 32B；accept（expect=0）可假绿。  
- **定稿 KB**：[`AscendC-MULTI_INST-标量GM写丢32B-知识库.md`](AscendC-MULTI_INST-标量GM写丢32B-知识库.md)  
- **工程图**：`docs/rg-ascendc-engineering.yaml` · `D-HOST-GM-LOCAL-DATACOPY` 等  
- **落地**：44/65 KeyGen 移植 pk DataCopy；KeyGen skLocal+DataCopy；Verify `kOkStrideBytes=32` + WriteOk DataCopy  

## 诚实边界

| 已证 | 未做 |
|------|------|
| Host ExpandS / PACK / KeyGen_internal | 真 UB 零 GM + Gather 合并 pipe |
| 设备 Gather NTT/INTT 整包 KeyGen | 点积向量化（Sign 战役） |
| NPU KeyGen Σus + 满核 MULTI_INST（DataCopy pk） | 升 Γ（仍 retrospective） |

本 T Host 探针链 `M_probe=∅`；设备/NPU 证据不催升 Γ。
