# 2026-09-30 — ML-DSA 多参数组规矩钉死 · T-MLDSA-44-KEYGEN Expand

**关键字**：一算子一刀 · formal-method · reasoning-graph-skill · cannbot-skills · 参数影响分析 · Methodology Reviewer · ML-DSA-44 KeyGen

## 决策

1. **不做全集**：44/65 的 KeyGen/Sign/Verify **串行**，锁序  
   `44-KeyGen → 65-KeyGen → 65-Sign → 65-Verify → 44-Sign → 44-Verify`。  
2. **Skill 三联强制**：方法论门禁 + RG 校验/积累 + cannbot 审计挂钩。  
3. **编码前硬门禁**：先交参数影响分析（可复用 / 须重证 / 须新开）；**禁** 87 改常量硬套。  
4. **阶段门禁**：每阶段结束独立 Methodology Reviewer（G1–G8）；未 PASS 禁开下一队首。  
5. **现行 \(T\)**：`T-MLDSA-44-KEYGEN`（aiv-ntt · `permit=DENIED`）；队首 Probe=`C-DSA44-SAMPLE-KEYGEN`。

## 产物

| 路径 | 用途 |
|------|------|
| [`docs/notes/F204-ML-DSA-多参数组-aiv-ntt-工作模式.md`](../../docs/notes/F204-ML-DSA-多参数组-aiv-ntt-工作模式.md) | 规矩正文 |
| [`docs/notes/F204-ML-DSA-44-KeyGen-参数影响与缺项.md`](../../docs/notes/F204-ML-DSA-44-KeyGen-参数影响与缺项.md) | 44 vs 87 KeyGen 影响 |
| [`docs/specs/fips204-mldsa44-parameter-card.md`](../../docs/specs/fips204-mldsa44-parameter-card.md) | 参数卡 |
| [`docs/specs/closure-tables/T-MLDSA-44-KEYGEN.yaml`](../../docs/specs/closure-tables/T-MLDSA-44-KEYGEN.yaml) | 现行 CT |
| [`docs/rg-mldsa44-keygen.yaml`](../../docs/rg-mldsa44-keygen.yaml) | 战役 RG（`rg_validate` OK） |
| `graph.yaml` · `C-DSA44-*` | candidate 入库；PARAM-CARD `tests_ok` |

## 缺项摘要（有界）

- **可挂靠**：`C-DSA-MOD-Q` / aiv-ntt（同 \(q,n\)）— 进 `missing`+`infer_from_tests_ok`。  
- **须重证**：ExpandS η=2@(4,4)、pk/sk 1312/2560、顶层 KeyGen — **不得**直接 reuse 钉死 87 的 `C-DSA-SAMPLE-KEYGEN`/`C-DSA-PACK-KEY`。  
- **本 T 不做**：γ₁/γ₂、Sign/Verify、65、examples/。

## SAMPLE Probe（Host）

- 共享库：`library/shared/f204_sample_keygen_44/`（**未改** 87 `f204_sample_keygen`，仍 kK=8,kL=7）  
- 探针：`ascendc-tests/probe-f204-aiv-ntt-sample-keygen-44/run.sh` → **ALL PASS**  
- 契约：η=2 · `(k,ℓ)=(4,4)` · nonce `0..7`（L+K）· Python hashlib ↔ tiny_sha3 逐系数  
- INDEX：`ascendc-tests/INDEX.md` · `library/shared/INDEX.md` 已登记  

## Reviewer

- Expand：PASS（见 reviews）  
- SAMPLE Probe：首轮 FAIL（INDEX/CT/抢跑 PACK）→ 整改后复验。  

## PACK / KEYGEN Host

- PACK：`probe-f204-aiv-ntt-pack-key-44` ALL PASS · Reviewer PASS  
- KEYGEN Host：`probe-f204-aiv-ntt-keygen-host-44` ACVP ML-DSA-44 **×25** + PACK 交叉 PASS；顶层 `C-DSA44-KEYGEN.tests_ok` 仍 false（Device 未齐）

## 下一刀

KEYGEN-Host Reviewer PASS 后 → Device Gather KeyGen-44（另探针；禁 examples/）。
