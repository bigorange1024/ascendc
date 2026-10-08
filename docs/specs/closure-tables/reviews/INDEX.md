# closure-tables/reviews — 阶段门禁评估记录

Skill：`.cursor/skills/formal-method/references/stage-gate-review.md`

| 记录 | 阶段 | 结论 |
|------|------|------|
| [`T-SLHDSA-SHAKE-VEC-Probe-E2-20261008.md`](T-SLHDSA-SHAKE-VEC-Probe-E2-20261008.md) | Probe E2/E3（WOTS-BATCH · tick 3322365） | **PASS**（r1 FAIL→r2；队首→FORS-BATCH-SIM） |
| [`T-SLHDSA-SHAKE-VEC-Probe-E1-20261008.md`](T-SLHDSA-SHAKE-VEC-Probe-E1-20261008.md) | Probe E1（BATCH-BRIDGE · CPU+SIM） | **PASS**（r1 FAIL→r2；队首→WOTS-BATCH-SIM） |
| [`T-SLHDSA-SHAKE-VEC-Expand-20261008.md`](T-SLHDSA-SHAKE-VEC-Expand-20261008.md) | Expand（SLH 批哈希向量化 · SIM 优先） | **PASS**（r1 FAIL→r2；批准队首 BATCH-BRIDGE） |
| [`T-SLHDSA-SHAKE-128-HOST-Probe-20261006.md`](T-SLHDSA-SHAKE-128-HOST-Probe-20261006.md) | Probe→Stop（SLH-DSA-SHAKE-128s/f Host smoke） | **PASS**（1 minor：PENDING_CERT 已补） |
| [`T-MLDSA-CUBE-KEYGEN-WAVE-Probe-KeyGen65-87-2026-10-03.md`](T-MLDSA-CUBE-KEYGEN-WAVE-Probe-KeyGen65-87-2026-10-03.md) | Probe→Stop（KeyGen 65/87 收束 · tick 3045077 / 4796382） | **PASS**（1 minor：RG yaml 台账滞后） |
| [`T-MLDSA-CUBE-KEYGEN-WAVE-Probe-KeyGen44-2026-10-03.md`](T-MLDSA-CUBE-KEYGEN-WAVE-Probe-KeyGen44-2026-10-03.md) | Probe（C-DSA44-KEYGEN-CUBE · 1-launch MIX · tick 1929816） | **PASS**（2 minor：PENDING 行已补；orphan stages 已删） |
| [`T-MLDSA-CUBE-KEYGEN-WAVE-Probe-INTT-2026-10-02.md`](T-MLDSA-CUBE-KEYGEN-WAVE-Probe-INTT-2026-10-02.md) | Probe（C-DSA-CUBE-INTT · CPU+SIM tick 32225） | **PASS**（2 minor：队首滞后 + PENDING 行） |
| [`T-MLDSA-CUBE-KEYGEN-WAVE-Expand-2026-10-02-r2.md`](T-MLDSA-CUBE-KEYGEN-WAVE-Expand-2026-10-02-r2.md) | Expand（cube-ntt KeyGen 波 · W0 · r2） | **PASS**（r1 FAIL→r2；G1–G8 闭合） |
| [`T-MLDSA-CUBE-KEYGEN-WAVE-Expand-2026-10-02.md`](T-MLDSA-CUBE-KEYGEN-WAVE-Expand-2026-10-02.md) | Expand（cube-ntt KeyGen 波 · W0 · r1） | **FAIL**（G1/G3/G5：幽灵 id + missing⊈dep_star + 缺 RG） |
| [`T-MLDSA-44-VERIFY-Archive-20260930.md`](T-MLDSA-44-VERIFY-Archive-20260930.md) | Archive（44-Verify Host+Device · accept 2102017） | **PASS**（r1 FAIL→r2） |
| [`T-MLDSA-44-VERIFY-Probe-HOST-20260930.md`](T-MLDSA-44-VERIFY-Probe-HOST-20260930.md) | Probe（C-DSA44-VERIFY-INTERNAL Host · ACVP×15） | **PASS** |
| [`T-MLDSA-44-VERIFY-Expand-20260930.md`](T-MLDSA-44-VERIFY-Expand-20260930.md) | Expand（44-Verify · γ 双叉） | **PASS** |
| [`T-MLDSA-44-SIGN-Archive-20260930.md`](T-MLDSA-44-SIGN-Archive-20260930.md) | Archive（44-Sign Host+Device · tick 6732003） | **PASS** |
| [`T-MLDSA-44-SIGN-Probe-HOST-20260930.md`](T-MLDSA-44-SIGN-Probe-HOST-20260930.md) | Probe（C-DSA44-SIGN-INTERNAL Host · ACVP×30） | **PASS** |
| [`T-MLDSA-44-SIGN-Probe-EXPAND-A-20260930.md`](T-MLDSA-44-SIGN-Probe-EXPAND-A-20260930.md) | Probe（C-DSA44-EXPAND-A Host · (4,4)） | **PASS** |
| [`T-MLDSA-44-SIGN-Probe-SIB-20260930.md`](T-MLDSA-44-SIGN-Probe-SIB-20260930.md) | Probe（C-DSA44-SAMPLE-IN-BALL Host · τ=39） | **PASS** |
| [`T-MLDSA-44-SIGN-Probe-EXPAND-MASK-20260930.md`](T-MLDSA-44-SIGN-Probe-EXPAND-MASK-20260930.md) | Probe（C-DSA44-EXPAND-MASK Host · γ₁=2¹⁷） | **PASS** |
| [`T-MLDSA-44-SIGN-Probe-PACK-SIG-20260930.md`](T-MLDSA-44-SIGN-Probe-PACK-SIG-20260930.md) | Probe（C-DSA44-PACK-SIG Host · σ=2420） | **PASS**（r1 FAIL→r2） |
| [`T-MLDSA-44-SIGN-Probe-ROUNDING-20260930.md`](T-MLDSA-44-SIGN-Probe-ROUNDING-20260930.md) | Probe（C-DSA44-ROUNDING Host · γ₂=/88） | **PASS** |
| [`T-MLDSA-44-SIGN-Expand-20260930.md`](T-MLDSA-44-SIGN-Expand-20260930.md) | Expand（44-Sign · γ 双叉） | **PASS**（r1 FAIL→r2） |
| [`T-MLDSA-65-VERIFY-Archive-20260930.md`](T-MLDSA-65-VERIFY-Archive-20260930.md) | Archive（65-Verify Host+Device） | **PASS**（r1 FAIL→r2） |
| [`T-MLDSA-65-VERIFY-Probe-HOST-20260930.md`](T-MLDSA-65-VERIFY-Probe-HOST-20260930.md) | Probe（65-Verify Host ACVP tg10×15） | **PASS**（r1 FAIL→r2） |
| [`T-MLDSA-65-VERIFY-Expand-20260930.md`](T-MLDSA-65-VERIFY-Expand-20260930.md) | Expand（65-Verify） | **PASS**（r1 FAIL→r2） |
| [`T-MLDSA-65-KEYGEN-Expand-20260930.md`](T-MLDSA-65-KEYGEN-Expand-20260930.md) | Expand（65-KeyGen · η=4） | **PASS** |
| [`T-MLDSA-65-KEYGEN-Archive-20260930.md`](T-MLDSA-65-KEYGEN-Archive-20260930.md) | Archive（65-KeyGen Host+Device） | **PASS**（r1 FAIL→r2） |
| [`T-MLDSA-65-SIGN-Archive-20260930.md`](T-MLDSA-65-SIGN-Archive-20260930.md) | Archive（65-Sign Host+Device） | **PASS** |
| [`T-MLDSA-65-SIGN-Expand-20260930.md`](T-MLDSA-65-SIGN-Expand-20260930.md) | Expand（65-Sign） | **PASS** |
| [`T-MLDSA-44-KEYGEN-Expand-20260930.md`](T-MLDSA-44-KEYGEN-Expand-20260930.md) | Expand（多参数组规矩 · 44-KeyGen） | **PASS**（r1 FAIL→r2；1 minor） |
| [`T-MLDSA-44-KEYGEN-Probe-SAMPLE-20260930.md`](T-MLDSA-44-KEYGEN-Probe-SAMPLE-20260930.md) | Probe（C-DSA44-SAMPLE-KEYGEN Host） | **PASS**（r1 FAIL→r2） |
| [`T-MLDSA-44-KEYGEN-Probe-PACK-20260930.md`](T-MLDSA-44-KEYGEN-Probe-PACK-20260930.md) | Probe（C-DSA44-PACK-KEY Host） | **PASS** |
| [`T-MLDSA-44-KEYGEN-Probe-KEYGEN-HOST-20260930.md`](T-MLDSA-44-KEYGEN-Probe-KEYGEN-HOST-20260930.md) | Probe（C-DSA44-KEYGEN Host ACVP×25） | **PASS**（r1 FAIL→r2） |
| [`T-MLDSA-44-KEYGEN-Probe-DEVICE-20260930.md`](T-MLDSA-44-KEYGEN-Probe-DEVICE-20260930.md) | Probe（C-DSA44-KEYGEN Device · SIM tick 1577075） | **PASS** |
| [`T-MLDSA-87-KEYGEN-Probe-20260925.md`](T-MLDSA-87-KEYGEN-Probe-20260925.md) | Probe（C-DSA-MOD-Q Host） | PASS |
| [`T-MLDSA-87-KEYGEN-Probe-SAMPLE-20260925.md`](T-MLDSA-87-KEYGEN-Probe-SAMPLE-20260925.md) | Probe（C-DSA-SAMPLE-KEYGEN Host ExpandS · aiv-ntt） | PASS |
| [`T-MLDSA-87-KEYGEN-Probe-PACK-KEYGEN-20260925.md`](T-MLDSA-87-KEYGEN-Probe-PACK-KEYGEN-20260925.md) | Probe（PACK + Host KEYGEN ACVP · aiv-ntt） | PASS |
| [`T-MLDSA-87-KEYGEN-Probe-DEVICE-GATHER-20260928.md`](T-MLDSA-87-KEYGEN-Probe-DEVICE-GATHER-20260928.md) | Probe（Device Gather aiv-ntt · tick=4668183） | **PASS** |
| [`T-MLDSA-87-KEYGEN-Probe-STABLE-MULTI-INST-NPU-20260930.md`](T-MLDSA-87-KEYGEN-Probe-STABLE-MULTI-INST-NPU-20260930.md) | Probe（stable/incubating MULTI_INST NPU · pk DataCopy） | **PASS** |
| [`T-MLDSA-87-SIGN-Probe-ROUNDING-20260928.md`](T-MLDSA-87-SIGN-Probe-ROUNDING-20260928.md) | Probe（C-DSA-ROUNDING Host · Sign autopilot） | **PASS**（r1 FAIL→r2） |
| [`T-MLDSA-87-SIGN-Probe-PACK-SIG-20260928.md`](T-MLDSA-87-SIGN-Probe-PACK-SIG-20260928.md) | Probe（C-DSA-PACK-SIG Host · Sign autopilot） | **PASS**（r1 FAIL→r2） |
| [`T-MLDSA-87-SIGN-Probe-EXPAND-MASK-20260928.md`](T-MLDSA-87-SIGN-Probe-EXPAND-MASK-20260928.md) | Probe（C-DSA-EXPAND-MASK Host · Sign autopilot） | **PASS** |
| [`T-MLDSA-87-SIGN-Probe-SAMPLE-IN-BALL-20260928.md`](T-MLDSA-87-SIGN-Probe-SAMPLE-IN-BALL-20260928.md) | Probe（C-DSA-SAMPLE-IN-BALL Host · Sign autopilot） | **PASS** |
| [`T-MLDSA-87-SIGN-Probe-EXPAND-A-20260928.md`](T-MLDSA-87-SIGN-Probe-EXPAND-A-20260928.md) | Probe（C-DSA-EXPAND-A Host · Sign autopilot） | **PASS** |
| [`T-MLDSA-87-SIGN-Probe-SIGN-INTERNAL-HOST-20260928.md`](T-MLDSA-87-SIGN-Probe-SIGN-INTERNAL-HOST-20260928.md) | Probe（C-DSA87-SIGN-INTERNAL Host · S2） | **PASS** |
| [`T-MLDSA-87-SIGN-Probe-SIGN-INTERNAL-DEVICE-20260928.md`](T-MLDSA-87-SIGN-Probe-SIGN-INTERNAL-DEVICE-20260928.md) | Probe（C-DSA87-SIGN-INTERNAL Device 标量 · S3） | **PASS** |
| [`T-MLDSA-87-SIGN-Probe-SIGN-INTERNAL-DEVICE-S4-20260928.md`](T-MLDSA-87-SIGN-Probe-SIGN-INTERNAL-DEVICE-S4-20260928.md) | Probe（Device S4 正向 aiv-ntt · tick=7446383） | **PASS**（minor：INTT 标量） |
| [`T-MLDSA-87-SIGN-Probe-SIGN-INTERNAL-DEVICE-S4-INTT-20260928.md`](T-MLDSA-87-SIGN-Probe-SIGN-INTERNAL-DEVICE-S4-INTT-20260928.md) | Probe（Device S4+ Gather-INTT · tick=6710050） | **PASS**（minor：点积标量） |

| [`T-MLDSA-87-SIGN-Probe-ARITH-WIRE-V1-20260929.md`](T-MLDSA-87-SIGN-Probe-ARITH-WIRE-V1-20260929.md) | Probe（arith-vec W1–W3 / Wire V1 · KeyGen 4406339 / Sign 6637690） | **PASS_WITH_NITS**（r1 FAIL→r2） |

| [`T-MLDSA-87-SIGN-Probe-ARITH-W45-20260929.md`](T-MLDSA-87-SIGN-Probe-ARITH-W45-20260929.md) | Probe（W4/W5 decompose/hint/chknorm/pack_w1 ADOPT 微探针） | **PASS_WITH_NITS** |
| [`T-MLDSA-87-SIGN-Probe-ARITH-WIRE-V2-20260929.md`](T-MLDSA-87-SIGN-Probe-ARITH-WIRE-V2-20260929.md) | Probe（Wire V2 Sign INTT-exit fuse · tick 6550017；KeyGen P2R REJECT） | **PASS_WITH_NITS** |
| [`T-MLDSA-87-VERIFY-Probe-HOST-20260929.md`](T-MLDSA-87-VERIFY-Probe-HOST-20260929.md) | Probe（Verify Host ACVP tg12×15） | **PASS**（r1 FAIL→r2） |
| [`T-MLDSA-87-VERIFY-Probe-DEVICE-20260929.md`](T-MLDSA-87-VERIFY-Probe-DEVICE-20260929.md) | Probe（Verify Device scalar · SIM tick 5477495） | **PASS** |
| [`T-MLDSA-87-VERIFY-Probe-V3-20260929.md`](T-MLDSA-87-VERIFY-Probe-V3-20260929.md) | Probe（V3 Gather aiv · tick 5156544 · ExpandA REJECT） | **PASS** |
| [`T-MLDSA-87-VERIFY-Probe-V3b-20260929.md`](T-MLDSA-87-VERIFY-Probe-V3b-20260929.md) | Probe（V3b INTT-exit UseHint fuse · tick 5061929 · SIM reject） | **PASS** |
| [`T-MLDSA-87-VERIFY-Probe-V3c-20260929.md`](T-MLDSA-87-VERIFY-Probe-V3c-20260929.md) | Probe（V3c SIM 全矩阵 E3–E7 REJECT · 最优=E2） | **PASS** |

命名：`<T-id>-<stage>-<YYYYMMDD>.md`（同日多轮加 `-r2`）。
