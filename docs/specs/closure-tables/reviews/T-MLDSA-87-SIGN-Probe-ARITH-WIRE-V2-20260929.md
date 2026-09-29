# Stage-gate review — T-MLDSA-87-SIGN · Probe · arith-vec Wire V2 (INTT-exit fuse)

| 项 | 值 |
|----|-----|
| CT | `docs/specs/closure-tables/T-MLDSA-87-SIGN.yaml` |
| stage | Probe（arith-vec Wire V2 — Sign INTT-exit fuse） |
| skill | `.cursor/skills/formal-method/references/stage-gate-review.md` |
| reviewed_at | 2026-09-29 |
| 升 Γ | **否**（retrospective；本评不催） |
| next | **Stop**（与 CT 一致） |

## Verdict: PASS_WITH_NITS

## 本波事实（抽查）

| 项 | 结果 | 证据 |
|----|------|------|
| Sign UB-fused INTT-exit | `InttPreReduce32CaddqDecompose` / `InttAddReduce32` / `InttSubFromReduce32` / `InttPostReduce32` | `aiv_ntt_fwd.hpp` · `dsa_gm_sign.hpp` |
| ChkNorm / PackW1 / MakeHint | 栈标量 | `dsa_gm_sign.hpp` |
| 点积 | 仍标量 `PolyPointwiseMontgomery` | 同文件 |
| 独立 RoundTrip | REJECT | KB / Sign STATUS / RG `D-REJECT-ROUNDTRIP` |
| KeyGen P2R 出口融 | REJECT：SIM **4478937** > Wire V1 **4406339**；回标量 | `keygen-wire-v2-sim.log` · `dsa_gm_keygen.hpp` |
| Sign CPU | ACVP tg12 tc166 · sig **4627B** PASS | `/opt/cursor/artifacts/sign-wire-v2-cpu.log` |
| Sign SIM | Total tick **6550017**（vs V1 6637690 ≈ **−1.3%**） | `/opt/cursor/artifacts/sign-wire-v2-sim.log` |
| KeyGen restore CPU | pk/sk ACVP PASS | `/opt/cursor/artifacts/keygen-wire-v1-restore-cpu.log` |
| RG | `rg_validate` OK · viz 已重生 | 战役 + `rg-capability-base` |
| Γ | 相关能力仍 `candidate`·`gamma: false` | `graph.yaml` |

## G1–G6

| Gate | 结论 | 说明 |
|------|------|------|
| G1 门禁 | **PASS** | DENIED；无 `examples/`；改动均在 `fill_whitelist`；未升 Γ / 未 push |
| G2 台账 | **PASS**（nit 已改） | CT / INDEX / PENDING / KB / STATUS / RG+viz；SIGN-INTERNAL evidence tick 已刷 6550017 |
| G3 落点 | **PASS** | 探针 + notes + CT/CG |
| G4 证据 | **PASS**（nit 已改） | 四日志可核对；KeyGen STATUS 标明 4406339 为 Wire V1 基线、本波未重跑 SIM |
| G5 诚实 | **PASS** | REJECT 诚实；点积标量 |
| G6 下一步 | **PASS** | `M_probe=[]` · `next_action=Stop` |

## Findings（评审时）

- [G2] SEV=minor — SIGN-INTERNAL evidence 旧 tick → **已改**（6550017）。
- [G4] SEV=minor — KeyGen STATUS 措辞 → **已改**（基线 + 未重跑 SIM）。

## Required fixes

（空；nits 已由主 Agent 整改。）

## Notes

本阶段可验收（功能+台账）。**勿催升 Γ**；点积仍拒；不擅自 push。


## Follow-up (2026-09-29 NPU)

- NPU scalar+vector Sign A/B **PASS** (`dsa87_scalar_vector_npu_20260929T092557Z`): aiv **3113.700** / scalar **3595.520** µs.
- Full matrix: `qa/2026-09/2026-09-29-DSA-WireV2与KEM全算子满核NPU全量.md`.
