# 2026-10-01 — ML-DSA incubating ↔ liboqs 正确性 + roundtrip

**目标**：补全与 liboqs 同 I/O 的正确性对照与 KeyGen→Sign→Verify 闭环（晋级 stable 门禁）。

## 交付

| 件 | 路径 |
|----|------|
| liboqs 黑盒 | `scripts/liboqs_mldsa_ref.c`（`keygen` / `sign_internal` / `verify_internal`；44/65/87） |
| fixture | `scripts/liboqs_mldsa_fixture.py` |
| 对拍 | `scripts/liboqs_mldsa_vs_ascendc_verify.py` |
| RT | `scripts/incubating_mldsa_liboqs_roundtrip.sh` |
| EXT 喂数 | incubating `gen_data.py`：`DSA_KG_EXT_SEED` / `DSA_SIGN_EXT` / `DSA_VERIFY_EXT` |

## 验收（本仓 Cloud）

- **ACVP**：liboqs_mldsa_ref KeyGen 44/65/87 与 ACVP `internalProjection` 首向量 **pk/sk 逐字节一致**；Sign-87 det 与 ACVP sig 一致。
- **CPU RT**：`MLDSA_PARAMS="87 65 44" CPU_TRIALS=1` → KeyGen/Sign/Verify(accept+reject) **全 PASS**（log：`/opt/cursor/artifacts/mldsa_liboqs_rt_cpu.log`）。
- **SIM**：**弃用本轮**（Sign-44 SIM 单次 wall≈1800s timeout）；改 NPU。
- **NPU**：`bash scripts/cannlab/run_mldsa_liboqs_rt_from_agent.sh`（`SKIP_CPU=1 SKIP_SIM=1 NPU_TRIALS=1`）。

## 口径

- KeyGen：ξ(32) → pk/sk（`OQS_randombytes_custom` 注入 = KeyGen_internal）
- Sign：`signature_internal(sk, M, rnd, prelen=0)`
- Verify：`verify_internal(pk, M, σ, prelen=0)`；reject = 翻转 σ[0]
