# ascendc-tests — AscendC 临时探针场

| 规则 | 说明 |
|------|------|
| **定位** | **开发过程临时用例**；未来正式版工程可不收录本目录与 `graph-tests/` |
| **目录名** | `<简述>/`，不加 `exp-` |
| **`pass-` 前缀** | CPU + SIM 均已验收的终态探针 |
| **状态** | 各目录 `STATUS.md` |
| **闲置** | [`history/`](history/INDEX.md) — 曾用、现不入口 |
| **废弃** | [`frozen/`](frozen/INDEX.md) — 路线关闭；禁止抄 frozen |

**共用原语**：[`../library/shared/`](../library/shared/INDEX.md)。  
**自包含**：见 [用例自包含与设备全链约束.md](../docs/engineering/用例自包含与设备全链约束.md)。  
**KEM/PKE 现行交付**：[`../graph-tests/`](../graph-tests/INDEX.md) Ops12 FIXED。

---

## 目录结构（2026-09-16）

```text
ascendc-tests/
├── add_custom/                 # 冒烟
├── pass-shake*/ pass-toy*/ …   # 平台玩具 / 授权示例
├── pass-merged-kyber-mix-ntt256/
├── history/                    # ml-kem 整包 + hang/握手 fix-* 闲置
├── frozen/                     # 已关闭路线
└── INDEX.md
```

| 路径 | 角色 |
|------|------|
| [history/](history/INDEX.md) | **`ml-kem/` 整包**与 6× hang `fix-*` 已迁此 |
| [frozen/](frozen/INDEX.md) | 路线关闭；只读 |
| 下表本层玩具 | 仍作平台探针；**非** ML-KEM 交付入口 |

---

## 本层活跃（非 ML-KEM 参数组）

| 目录 | 简述 | CPU | SIM |
|------|------|-----|-----|
| [**probe-f205-slhdsa-shake128-keygen-device/**](probe-f205-slhdsa-shake128-keygen-device/) | FIPS 205 **SLH-DSA-SHAKE-128s/f AscendC 实验算子**（KeyGen/Sign/Verify CPU · Verify SIM 128f tick **34962909** / 128s **12299918** · WOTS **3365080**） | ✓ keygen/wots/sign/verify | ✓ wots/verify |
| [**probe-f205-slhdsa-shake128-host/**](probe-f205-slhdsa-shake128-host/) | （辅）liboqs Host smoke；**主实验见上条 AscendC** | ✓ host | — |
| [**probe-f204-aiv-ntt-author/**](probe-f204-aiv-ntt-author/) | 原作者 aiv-ntt **ML-DSA 抽离**（自包含）；`C-DSA-AIV-NTT`；**KeyGen 实验路线** | ✓ | **≈14607** |
| [**probe-f204-aiv-ntt-intt-gather/**](probe-f204-aiv-ntt-intt-gather/) | Gather-INTT + **融合末乘 f**（无 N-pass）；`C-DSA-AIV-INTT` | ✓ | **≈16123** |
| [**probe-f204-aiv-ntt-arith-vec/**](probe-f204-aiv-ntt-arith-vec/) | **arith-vec** W1–W5；Reduce32 Wire；V2 REJECT；W4/W5 ADOPT（未嵌）；`C-DSA-ARITH-VEC` | ✓ | r32 **13303**；dec **30093**；pack_w1 **366629** |
| [**probe-f204-aiv-ntt-sample-keygen/**](probe-f204-aiv-ntt-sample-keygen/) | **aiv-ntt 路线** KeyGen ExpandS Host（`C-DSA-SAMPLE-KEYGEN`）；η=2 · **87 (8,7)** | ✓ host | — |
| [**probe-f204-aiv-ntt-sample-keygen-44/**](probe-f204-aiv-ntt-sample-keygen-44/) | **aiv-ntt** ExpandS Host（`C-DSA44-SAMPLE-KEYGEN`）；η=2 · **44 (4,4)**；与 87 目录分立 | ✓ host | — |
| [**probe-f204-aiv-ntt-sample-keygen-65/**](probe-f204-aiv-ntt-sample-keygen-65/) | **aiv-ntt** ExpandS Host（`C-DSA65-SAMPLE-KEYGEN`）；**η=4** · **65 (6,5)** | ✓ host | — |
| [**probe-f204-aiv-ntt-pack-key/**](probe-f204-aiv-ntt-pack-key/) | **aiv-ntt 路线** pk/sk pack Host（`C-DSA-PACK-KEY`）· **87** | ✓ host | — |
| [**probe-f204-aiv-ntt-pack-key-44/**](probe-f204-aiv-ntt-pack-key-44/) | **aiv-ntt** pk/sk pack Host（`C-DSA44-PACK-KEY`）；pk=1312 sk=2560；与 87 分立 | ✓ host | — |
| [**probe-f204-aiv-ntt-pack-key-65/**](probe-f204-aiv-ntt-pack-key-65/) | **aiv-ntt** pk/sk pack Host（`C-DSA65-PACK-KEY`）；η=4；pk=1952 sk=4032 | ✓ host | — |
| [**probe-f204-aiv-ntt-rounding/**](probe-f204-aiv-ntt-rounding/) | **aiv-ntt 路线** rounding Host（`C-DSA-ROUNDING`）；vs vendor | ✓ host | — |
| [**probe-f204-aiv-ntt-rounding-44/**](probe-f204-aiv-ntt-rounding-44/) | **aiv-ntt** rounding Host（`C-DSA44-ROUNDING`）；γ₂=/88 · vs MODE=2 vendor | ✓ host | — |
| [**probe-f204-aiv-ntt-pack-sig/**](probe-f204-aiv-ntt-pack-sig/) | **aiv-ntt 路线** sig/w1/hint pack Host（`C-DSA-PACK-SIG`） | ✓ host | — |
| [**probe-f204-aiv-ntt-pack-sig-44/**](probe-f204-aiv-ntt-pack-sig-44/) | **aiv-ntt** PackSig Host（`C-DSA44-PACK-SIG`）；σ=2420 · γ₁=2¹⁷ · POLYZ=576 · POLYW1=192 | ✓ host | — |
| [**probe-f204-aiv-ntt-pack-sig-65/**](probe-f204-aiv-ntt-pack-sig-65/) | **aiv-ntt** PackSig Host（`C-DSA65-PACK-SIG`）；σ=3309 | ✓ host | — |
| [**probe-f204-aiv-ntt-expand-mask/**](probe-f204-aiv-ntt-expand-mask/) | **aiv-ntt 路线** ExpandMask Host（`C-DSA-EXPAND-MASK`） | ✓ host | — |
| [**probe-f204-aiv-ntt-expand-mask-44/**](probe-f204-aiv-ntt-expand-mask-44/) | **aiv-ntt** ExpandMask Host（`C-DSA44-EXPAND-MASK`）；γ₁=2¹⁷ · ℓ=4 · vs MODE=2 vendor | ✓ host | — |
| [**probe-f204-aiv-ntt-expand-mask-65/**](probe-f204-aiv-ntt-expand-mask-65/) | **aiv-ntt** ExpandMask Host（`C-DSA65-EXPAND-MASK`）；ℓ=5 | ✓ host | — |
| [**probe-f204-aiv-ntt-sample-in-ball/**](probe-f204-aiv-ntt-sample-in-ball/) | **aiv-ntt 路线** SampleInBall Host（`C-DSA-SAMPLE-IN-BALL`） | ✓ host | — |
| [**probe-f204-aiv-ntt-sample-in-ball-44/**](probe-f204-aiv-ntt-sample-in-ball-44/) | **aiv-ntt** SampleInBall Host（`C-DSA44-SAMPLE-IN-BALL`）；τ=39 · ĉ=32 · python golden | ✓ host | — |
| [**probe-f204-aiv-ntt-sample-in-ball-65/**](probe-f204-aiv-ntt-sample-in-ball-65/) | **aiv-ntt** SampleInBall Host（`C-DSA65-SAMPLE-IN-BALL`）；τ=49 | ✓ host | — |
| [**probe-f204-aiv-ntt-expand-a/**](probe-f204-aiv-ntt-expand-a/) | **aiv-ntt 路线** ExpandA Host（`C-DSA-EXPAND-A`） | ✓ host | — |
| [**probe-f204-aiv-ntt-expand-a-44/**](probe-f204-aiv-ntt-expand-a-44/) | **aiv-ntt** ExpandA Host（`C-DSA44-EXPAND-A`）；(4,4) · vs MODE=2 vendor | ✓ host | — |
| [**probe-f204-aiv-ntt-expand-a-65/**](probe-f204-aiv-ntt-expand-a-65/) | **aiv-ntt** ExpandA Host（`C-DSA65-EXPAND-A`）；(6,5) | ✓ host | — |
| [**probe-f204-aiv-ntt-sign-host/**](probe-f204-aiv-ntt-sign-host/) | **aiv-ntt 路线** Sign_internal Host（`C-DSA87-SIGN-INTERNAL`）；ACVP×30 | ✓ host | — |
| [**probe-f204-aiv-ntt-sign-host-44/**](probe-f204-aiv-ntt-sign-host-44/) | **aiv-ntt** Sign Host（`C-DSA44-SIGN-INTERNAL` Host）；ACVP tg8+tg20×30 · σ=2420 | ✓ host | — |
| [**probe-f204-aiv-ntt-sign-host-65/**](probe-f204-aiv-ntt-sign-host-65/) | **aiv-ntt** Sign Host（`C-DSA65-SIGN-INTERNAL` Host）；ACVP×30 | ✓ host | — |
| [**probe-f204-aiv-ntt-verify-host/**](probe-f204-aiv-ntt-verify-host/) | **aiv-ntt 路线** Verify_internal Host（`C-DSA87-VERIFY-INTERNAL`）；ACVP tg12×15 | ✓ host | — |
| [**probe-f204-aiv-ntt-verify-host-44/**](probe-f204-aiv-ntt-verify-host-44/) | **aiv-ntt** Verify Host（`C-DSA44-VERIFY-INTERNAL` Host）；ACVP tg8×15 · accept=3 reject=12 · pk=1312 σ=2420 | ✓ host | — |
| [**probe-f204-aiv-ntt-verify-host-65/**](probe-f204-aiv-ntt-verify-host-65/) | **aiv-ntt** Verify Host（`C-DSA65-VERIFY-INTERNAL` Host）；ACVP tg10×15 · accept=3 reject=12 | ✓ host | — |
| [**probe-f204-aiv-ntt-verify-device/**](probe-f204-aiv-ntt-verify-device/) | **aiv-ntt** Verify 设备（默认 E2 fuse；`VERIFY_EXP` SIM 矩阵）；ACVP tg12 | ✓ cpu | ✓ sim **5061929**；E3–E7 REJECT |
| [**probe-f204-aiv-ntt-verify-device-65/**](probe-f204-aiv-ntt-verify-device-65/) | **aiv-ntt** Verify Device（`C-DSA65-VERIFY-INTERNAL`）；(6,5)·E2 Gather+UseHint；ACVP tg10 accept+reject | ✓ cpu | ✓ sim **3433926**（accept）/ **3123639**（reject） |
| [**probe-f204-aiv-ntt-verify-device-44/**](probe-f204-aiv-ntt-verify-device-44/) | **aiv-ntt** Verify Device（`C-DSA44-VERIFY-INTERNAL`）；(4,4)·E2 Gather+UseHint **/88**；ACVP tg8 accept+reject | ✓ cpu | ✓ sim **2102017**（accept）/ **2320635**（reject） |
| [**probe-f204-aiv-ntt-keygen-host/**](probe-f204-aiv-ntt-keygen-host/) | **aiv-ntt 路线** KeyGen_internal Host（`C-DSA87-KEYGEN`）；ACVP×25 · **87** | ✓ host | — |
| [**probe-f204-aiv-ntt-keygen-host-44/**](probe-f204-aiv-ntt-keygen-host-44/) | **aiv-ntt** KeyGen Host（`C-DSA44-KEYGEN` Host 波）；ACVP ML-DSA-44×25 + PACK-44；与 87 分立 | ✓ host | — |
| [**probe-f204-aiv-ntt-keygen-host-65/**](probe-f204-aiv-ntt-keygen-host-65/) | **aiv-ntt** KeyGen Host（`C-DSA65-KEYGEN`）；ACVP×25 · η=4 | ✓ host | — |
| [**probe-f204-aiv-ntt-keygen-device-44/**](probe-f204-aiv-ntt-keygen-device-44/) | **aiv-ntt** KeyGen Device（`C-DSA44-KEYGEN`）；Gather；CPU+SIM tick **1577075** | ✓ | ✓ |
| [**probe-f204-aiv-ntt-keygen-device-65/**](probe-f204-aiv-ntt-keygen-device-65/) | **aiv-ntt** KeyGen Device（`C-DSA65-KEYGEN`）；η=4 Gather；SIM tick **2761251** | ✓ | ✓ |
| [**probe-f204-aiv-ntt-keygen-device/**](probe-f204-aiv-ntt-keygen-device/) | **aiv-ntt 路线** KeyGen_internal 设备（1-launch AIV 标量）；ACVP tc0 | ✓ | **4850517** |
| [**probe-f204-aiv-ntt-sign-device/**](probe-f204-aiv-ntt-sign-device/) | **aiv-ntt 路线** Sign_internal 设备（`SIGN_NTT=aiv` Gather 正向 · S4）；ACVP tg12 | ✓ cpu | ✓ sim tick **7446383** |
| [**probe-f204-aiv-ntt-sign-device-44/**](probe-f204-aiv-ntt-sign-device-44/) | **aiv-ntt** Sign Device（`C-DSA44-SIGN-INTERNAL`）；γ₁=2¹⁷ · γ₂=/88 · SIM tick **6732003** | ✓ cpu | ✓ sim |
| [**probe-f204-aiv-ntt-sign-device-65/**](probe-f204-aiv-ntt-sign-device-65/) | **aiv-ntt** Sign Device（`C-DSA65-SIGN-INTERNAL`）；SIM tick **4465110** | ✓ | ✓ |
| [**probe-f203-aiv-multi-inst-kem-keygen/**](probe-f203-aiv-multi-inst-kem-keygen/) | **T23** · ML-KEM-1024 KeyGen · **每 AIV 一实例**（`MULTI_INST`/`blockDim=N`）；非单核×N | ✓ N=2 | **1361576** |
| [**probe-f203-aiv-multi-inst-kem-encaps/**](probe-f203-aiv-multi-inst-kem-encaps/) | **T23** · ML-KEM-1024 Encaps · aiv-ntt · 每 AIV 一实例 | ✓ N=2 | — |
| [**probe-f203-aiv-multi-inst-kem-encaps-k2/**](probe-f203-aiv-multi-inst-kem-encaps-k2/) | **T23** · ML-KEM-512 Encaps · aiv-ntt · 每 AIV 一实例 | 待测 | — |
| [**probe-f203-aiv-multi-inst-kem-encaps-k3/**](probe-f203-aiv-multi-inst-kem-encaps-k3/) | **T23** · ML-KEM-768 Encaps · aiv-ntt · 每 AIV 一实例 | 待测 | — |
| [**probe-f203-aiv-multi-inst-kem-decaps/**](probe-f203-aiv-multi-inst-kem-decaps/) | **T23** · ML-KEM-1024 Decaps · aiv-ntt · 每 AIV 一实例 | ✓ N=2 | — |
| [**probe-f203-aiv-multi-inst-kem-decaps-k2/**](probe-f203-aiv-multi-inst-kem-decaps-k2/) | **T23** · ML-KEM-512 Decaps · aiv-ntt · 每 AIV 一实例 | 待测 | — |
| [**probe-f203-aiv-multi-inst-kem-decaps-k3/**](probe-f203-aiv-multi-inst-kem-decaps-k3/) | **T23** · ML-KEM-768 Decaps · aiv-ntt · 每 AIV 一实例 | 待测 | — |
| [**probe-f203-cube-multi-inst-kem-keygen/**](probe-f203-cube-multi-inst-kem-keygen/) | **T23** · 每 AIC 一实例（cube MIX；满卡≤20） | SIM N=1/2 ✓ | **1195898** |
| [**probe-f203-cube-multi-inst-kem-decaps/**](probe-f203-cube-multi-inst-kem-decaps/) | **T23** · ML-KEM-1024 Decaps · cube-ntt · 每 AIC 一实例（满卡≤20） | ✓ CPU N=2 | — |
| [**probe-f203-cube-multi-inst-kem-decaps-k2/**](probe-f203-cube-multi-inst-kem-decaps-k2/) | **T23** · ML-KEM-512 Decaps · cube-ntt · 每 AIC 一实例 | ✓ CPU N=2 | — |
| [**probe-f203-cube-multi-inst-kem-decaps-k3/**](probe-f203-cube-multi-inst-kem-decaps-k3/) | **T23** · ML-KEM-768 Decaps · cube-ntt · 每 AIC 一实例 | ✓ CPU N=2 | — |
| [**probe-f203-cube-multi-inst-kem-encaps/**](probe-f203-cube-multi-inst-kem-encaps/) | **T23** · ML-KEM-1024 Encaps · cube-ntt · 每 AIC 一实例（满卡≤20） | ✓ CPU N=2 | — |
| [**probe-f203-cube-multi-inst-kem-encaps-k2/**](probe-f203-cube-multi-inst-kem-encaps-k2/) | **T23** · ML-KEM-512 Encaps · cube-ntt · 每 AIC 一实例 | ✓ CPU N=2 | — |
| [**probe-f203-cube-multi-inst-kem-encaps-k3/**](probe-f203-cube-multi-inst-kem-encaps-k3/) | **T23** · ML-KEM-768 Encaps · cube-ntt · 每 AIC 一实例 | ✓ CPU N=2 | — |
| [**probe-f204-cube-ntt-author/**](probe-f204-cube-ntt-author/) | cann-ntt **ML-DSA cube 抽离**（自包含）；`C-DSA-CUBE-NTT`；本 T **旁路** | ✓ | **36138** |
| [**probe-f204-cube-intt-author/**](probe-f204-cube-intt-author/) | **ML-DSA cube-INTT**（inverse BAT + 同流水线）；`C-DSA-CUBE-INTT`；KeyGen 波 W1 | ✓ CPU | **32225** |
| [**probe-f204-cube-keygen-device-44/**](probe-f204-cube-keygen-device-44/) | **ML-DSA-44 KeyGen · cube 1-launch MIX**；`C-DSA44-KEYGEN-CUBE` | ✓ CPU+SIM ACVP · tick 1929816 | — |
| [**probe-f204-cube-keygen-device-65/**](probe-f204-cube-keygen-device-65/) | **ML-DSA-65 KeyGen · cube 1-launch MIX**；`C-DSA65-KEYGEN-CUBE` | ✓ CPU+SIM ACVP · tick 3045077 | — |
| [**probe-f204-cube-keygen-device-87/**](probe-f204-cube-keygen-device-87/) | **ML-DSA-87 KeyGen · cube 1-launch MIX**；`C-DSA87-KEYGEN-CUBE` | ✓ CPU+SIM ACVP · tick 4796382 | — |
| [**probe-f204-cube-sign-device-44/**](probe-f204-cube-sign-device-44/) | **ML-DSA-44 Sign · cube 1-launch MIX**；`C-DSA44-SIGN-CUBE` | ✓ CPU+SIM ACVP · tick 7468511 | — |
| [**probe-f204-cube-sign-device-65/**](probe-f204-cube-sign-device-65/) | **ML-DSA-65 Sign · cube 1-launch MIX**；`C-DSA65-SIGN-CUBE` | ✓ CPU+SIM ACVP · tick 4187034 | — |
| [**probe-f204-cube-sign-device-87/**](probe-f204-cube-sign-device-87/) | **ML-DSA-87 Sign · cube 1-launch MIX**；`C-DSA87-SIGN-CUBE` | ✓ CPU+SIM ACVP · tick 5013436 | — |
| [**probe-f204-cube-verify-device-44/**](probe-f204-cube-verify-device-44/) | **ML-DSA-44 Verify · cube 1-launch MIX**；`C-DSA44-VERIFY-CUBE` | ✓ CPU+SIM ACVP · accept 2106910 / reject 2329598 | — |
| [**probe-f204-cube-verify-device-65/**](probe-f204-cube-verify-device-65/) | **ML-DSA-65 Verify · cube 1-launch MIX**；`C-DSA65-VERIFY-CUBE` | ✓ CPU+SIM ACVP · accept 2897088 / reject 2530317 | — |
| [**probe-f204-cube-verify-device-87/**](probe-f204-cube-verify-device-87/) | **ML-DSA-87 Verify · cube 1-launch MIX**；`C-DSA87-VERIFY-CUBE` | ✓ CPU+SIM ACVP · accept 3548417 / reject 3488891 | — |
| [**probe-f204-mod-q-host/**](probe-f204-mod-q-host/) | ML-DSA Z_q Host（`C-DSA-MOD-Q`）；无 CANN | ✓ host | — |
| [add_custom/](add_custom/) | 向量加法冒烟 | — | — |
| [**pass-shake128-ops-math-toy/**](pass-shake128-ops-math-toy/) | 共享核 SHAKE128 | ✓ | **12285** |
| [**pass-shake256-ascendc-toy/**](pass-shake256-ascendc-toy/) | 共享 SHAKE256 | ✓ | **12285** |
| [**pass-toy-mix-s123-byteencode-k2/**](pass-toy-mix-s123-byteencode-k2/) | MIX 玩具 S1→Cube | ✓ | ✓ |
| [**pass-merged-kyber-mix-ntt256/**](pass-merged-kyber-mix-ntt256/) | 授权 Kyber MIX NTT；非 FIPS | ✓ | **10348** |
| [**pass-toy-encrypt-fsm-gate-intt1/**](pass-toy-encrypt-fsm-gate-intt1/) | GATE↔INTT toy；不对正确性 | — | ✓ |
| [**pass-toy-encrypt-fsm-l18-skel1/**](pass-toy-encrypt-fsm-l18-skel1/) | NTT→GATE→INTT toy；不对正确性 | — | ✓ |
| [**pass-toy-decrypt-fsm-fused-skel1/**](pass-toy-decrypt-fsm-fused-skel1/) | Decrypt fused Soft×GATE toy；不对正确性 | — | ✓ |

~~`ml-kem/`~~ → [`history/ml-kem/`](history/ml-kem/)  
~~6× `fix-{encrypt,decrypt,toy}-*` hang 骨架~~ → [`history/`](history/INDEX.md)（对现行 Ops12 **无效**）  
~~`probe-f204-aiv-ntt/`~~ → [`frozen/frozen-probe-f204-aiv-ntt/`](frozen/frozen-probe-f204-aiv-ntt/)（本仓改造；**不作为能力**）

---

## 维护

新增临时探针 → 本层或子目录；退役 → `history/`；否决 → `frozen/`。  
**不要**再把大量 ML-KEM device 积木堆回本层活跃入口。
