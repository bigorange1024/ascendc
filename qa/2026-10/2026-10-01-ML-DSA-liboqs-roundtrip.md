# 2026-10-01 — ML-DSA incubating ↔ liboqs 正确性 + roundtrip

**目标**：补全与 liboqs 同 I/O 的正确性对照与 KeyGen→Sign→Verify 闭环。  
**门禁全文**：[`docs/specs/fips204-mldsa-incubating-liboqs-promotion-gate.md`](../docs/specs/fips204-mldsa-incubating-liboqs-promotion-gate.md)

## 交付

| 件 | 路径 |
|----|------|
| liboqs 黑盒 | `scripts/liboqs_mldsa_ref.c` |
| fixture / 对拍 | `liboqs_mldsa_fixture.py` · `liboqs_mldsa_vs_ascendc_verify.py` |
| RT | `scripts/incubating_mldsa_liboqs_roundtrip.sh`（支持 `MULTI_INST`） |
| NPU 驱动 | `scripts/cannlab/run_mldsa_liboqs_rt_from_agent.sh` |

## 验收

| 层 | 结果 | 日志 |
|----|------|------|
| ACVP ↔ ref | KeyGen 44/65/87 + Sign-87 det **一致** | （本机） |
| CPU RT N=1 ×3 | **9/9 PASS** | `/opt/cursor/artifacts/mldsa_liboqs_rt_cpu_t3*` |
| CPU RT MI=2 ×1 | **3/3 PASS** | `/opt/cursor/artifacts/mldsa_liboqs_rt_cpu_mi2*` |
| SIM | **弃用默认** | Sign ~1800s timeout |
| NPU RT | **未跑**（机启动失败） | — |

## 口径

- KeyGen：ξ(32) → pk/sk  
- Sign：`signature_internal(sk, M, rnd, prelen=0)`  
- Verify：`verify_internal`；reject = 翻 σ[0]
