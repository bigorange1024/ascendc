# ML-DSA Sign-44/65 · MULTI_INST golden FAIL — root cause

**Date**: 2026-10-07  
**Platform**: HiDevLab Ascend910B3 · `stable-fips204-mldsa-sign-aiv-ntt-{44,65}`  
**Status**: root cause identified · fix proposed · **not applied / not committed**

---

## Verdict

**Root cause**: under `MULTI_INST≥4`, device-side **scalar `__gm__ uint8_t` stores** in `PackSig` / `PolyZPack` / c̃ head write (and the temporary `PolyW1Pack` into `sig` GM) are **not reliably visible** on NPU. Same class of bug as KeyGen pk flush (already fixed via local assemble + MTE3 `DataCopy`). Sign still uses the old scalar GM write path; 65 INDEX already flagged it as an open DataCopy命题.

**Not** msg stride / `kMaxMsg`, workspace OOB, rnd layout, or stack hang.

---

## Evidence (HiDevLab NPU, `RUN_ITERS=1`, ACVP det)

Logs: [`sign44_mi_sweep.log`](sign44_mi_sweep.log) · [`sign65_mi_sweep.log`](sign65_mi_sweep.log)

### Sign-44 (`σ=2420`, tg8 tc106, `mlen=8192`)

| N | Result | Bad inst slots | Notes |
|---|--------|----------------|-------|
| 1 | **PASS** | — | |
| 2 | **PASS** | — | |
| 4 | **FAIL** (4 B) | `[3]` | first_off=**32** (start of z after c̃) |
| 8 | **FAIL** (36 B) | `[3,5]` | off 32… + hint tail 2416–2419 |
| 16 | **FAIL** (73 B) | `[2,4,9,14,15]` | mix of z-head + hint-tail zeros |
| 40 | **FAIL** (122 B) | `[3,5,8,9,13,14,19,20,25,30,34,36]` (12/40) | same pattern; user saw 159 B (run-to-run flake on which granules drop) |

Threshold: **fails starting at N=4** (N=1/2 green).

### Sign-65 (`σ=3309`, tg10 tc136, `mlen=4846`)

| N | Result | Bad inst slots |
|---|--------|----------------|
| 1 | **PASS** | — |
| 2 | **PASS** | — |
| 4 | **FAIL** (9 B) | `[3]` first_off=**48** (inside 64 B c̃) |
| 40 | **FAIL** (53 B) | `[2,6,9,12,19,22,29,32,37]` — z/c̃ head + **tail zeros** at 3303–3308 |

### Corruption signature (why it is PackSig scalar write, not algo)

1. **Most of each bad σ matches golden** — crypto path (reject sampling, NTT, challenge) is fine; only sparse byte ranges wrong.
2. **Offset ≥ c̃ length** (44: ≥32; 65: often ≥48 within/after c̃) and/or **last few bytes of σ → `00`**.
3. On 44, failed head bytes often start with `821e0300…` **identical across instances** while golden starts `589220fa…`. That is leftover **w1 temp** that `SignInternal` packed into `sig[0..K·192)` before overwriting with c̃ + `PackSig`. When `PackSig` scalar stores drop, old w1 bytes remain.
4. Hint-tail all-zero matches KeyGen’s “drop trailing 32 B granule” under multi-AIV scalar GM stores.
5. Sign-87 N=40 reported PASS in fullchip — same scalar `PackSig` still; treat as **timing luck / desync**, not a different write design. Same fix should be applied for robustness.

Workspace math (44): used ≈77 KiB ≪ `kWorkspaceBytes=128KiB` — **not OOB**.  
Msg packing: `mlen=8192=kMaxMsg` → packed `msg*n` equals stride layout; N=1/2 PASS with same gen_data — **not msg stride**.

---

## Code loci

| File | Lines / symbol | Role |
|------|----------------|------|
| `…/sign-aiv-ntt-44/include/dsa_gm_sign.hpp` | `PolyW1Pack` ~423–430 | scalar `__gm__ uint8` temp into `sig` |
| same | `PolyZPack` ~433–450 | scalar pack z → GM |
| same | `PackSig` ~456–479 | scalar z + hint → GM |
| same | `SignInternal` ~614–629, 716 | w1→sig GM, c̃ scalar store, `PackSig` |
| `…/aiv_mldsa_sign_gm.cpp` | 31–34, 56–58 | per-AIV `sigI` stride `kSigBytes` (unaligned) |
| `…/main.cpp` | 91, 156, 189–200 | host alloc/H2D/D2H at `kSigBytes*n` |
| **Precedent (fixed)** | `…/keygen-…-44/include/dsa_gm_keygen.hpp` ~332–361 | local `pkLocal` + `CopyWordsToGm` |
| **Precedent** | `…/keygen-…-44/include/aiv_ntt_engine.hpp` ~141–167 | `CopyWordsToGm` MTE3 |
| **Already noted** | `examples/stable/ml-dsa/ml-dsa-65/aiv-ntt/INDEX.md` L14 | “Sign PackSig 标量写保留（另立命题）” |

Sign-44 `MlDsaAivNttFwd` (**no** `CopyWordsToGm` yet) — must add (mirror KeyGen) or share a tiny helper.

---

## Suggested fix (do not commit in this session)

Mirror KeyGen: **assemble σ in UB/stack local, flush with 32 B–aligned `DataCopy`**. Also stop using `sig` GM as w1 scratch.

### 1. `params.hpp` (44 / 65 / 87 Sign)

```cpp
constexpr int kSigBytes = /* existing */;
/** GM 写出步长：DataCopy 须 32B 对齐；禁 MULTI_INST 下标量尾丢失。 */
constexpr int kSigBytesAligned = (kSigBytes + 31) & ~31; // 44→2432, 65→3328, 87→4640
```

### 2. `aiv_ntt_fwd.hpp` — add `CopyWordsToGm` (copy from KeyGen `aiv_ntt_engine.hpp` 141–167)

Use existing `dataBuf` (1024 B / 256 int32 cap) + `PipeBarrier` + `DataCopy`.

### 3. `dsa_gm_sign.hpp` — rewrite pack path

- Change `PolyW1Pack` / `PolyZPack` to take `uint8_t *` **local** (not `__gm__`).
- In `SignInternal`:
  - `uint8_t w1packed[kK * kPolyW1PackedBytes];` pack locally; `ShakeAbsorb(st, w1packed, …)` (**not** `ShakeAbsorbGm` on `sig`).
  - `uint8_t sigLocal[kSigBytesAligned]{};` write c̃ + `PackSig` into `sigLocal`.
  - `ops.fwd->CopyWordsToGm(sigGm, reinterpret_cast<const int32_t*>(sigLocal), kSigBytesAligned/4);`
- Keep `PackSig` logic; only destination changes to local.

### 4. Host / entry stride

- `aiv_mldsa_sign_gm.cpp`: `sigI = sig + u * kSigBytesAligned;`
- `main.cpp`: allocate / H2D / D2H / `WriteFile` using **`kSigBytesAligned * nInst`** for device buffer; when writing `output/sig.bin`, either:
  - write full aligned blob and teach `verify_result.py` to compare only first `kSigBytes` per slot, **or**
  - compact to `kSigBytes` per inst on host before write (preferred for golden layout).
- `gen_data.py` can keep packing golden at raw `SIG_BYTES` (no change) if verify compares compacted output.

### 5. Apply same change to Sign-65 (and Sign-87 for consistency)

65 Param | `kSigBytes` | `kSigBytesAligned` | `kSig%32` |
|-------|------------:|-------------------:|----------:|
| 44 | 2420 | 2432 | 20 |
| 65 | 3309 | 3328 | 13 |
| 87 | 4627 | 4640 | 19 |

**Critical**: do **not** `DataCopy` 2432 B into a tightly packed `2420*n` buffer — that OOB-stomps the next instance. Aligned **stride** is mandatory for MULTI_INST.

### 6. Acceptance

On HiDevLab:

```bash
for N in 1 2 4 8 16 40; do
  MULTI_INST=$N RUN_ITERS=1 ASCEND_DEVICE_ID=0 CANNLAB=1 \
    bash run.sh -r npu -v Ascend910B3
done
```

Expect all PASS for 44 and 65. Optional: CPU `MULTI_INST=4` smoke after rebuild.

### Stack note

`sigLocal[2432]` + `w1packed[768]` ≈ 3.2 KiB extra on AIV stack for 44. KeyGen already uses `pkLocal`/`skLocal` similarly. If SIM stack regresses, stage via GM workspace scratch instead of stack — NPU fullchip is the gating repro.

---

## Hypotheses closed

| Hypothesis | Result |
|------------|--------|
| msg stride / `kMaxMsg` | **Rejected** — N=1/2 PASS; sizes `8192*n` correct |
| workspace OOB | **Rejected** — 77 KiB used ≪ 128 KiB; per-AIV ws |
| rnd / reject layout | **Rejected** — `RUN_ITERS=1`, rnd=0; mostly-correct σ |
| stack hang / incomplete kernel | **Rejected** — kernel returns; partial byte errors |
| Scalar `__gm__` PackSig under multi-AIV | **Confirmed** — N≥4; leftover w1; zero tails; matches KeyGen precedent + 65 INDEX note |

---

## Exact files/lines to change (44 first)

1. `examples/stable/ml-dsa/ml-dsa-44/aiv-ntt/stable-fips204-mldsa-sign-aiv-ntt-44/include/params.hpp` — add `kSigBytesAligned` (~L42).
2. `…/include/aiv_ntt_fwd.hpp` — add `CopyWordsToGm` on `MlDsaAivNttFwd` (~after Init / before private).
3. `…/include/dsa_gm_sign.hpp` — `PolyW1Pack`/`PolyZPack`/`PackSig`/`SignInternal` (~423–716).
4. `…/aiv_mldsa_sign_gm.cpp` — `sigI` stride (~L33).
5. `…/main.cpp` — alloc / memcpy / compact write (~L91–203).
6. `…/scripts/verify_result.py` — only if output stays aligned-strided.

Then clone to Sign-65 (and 87) counterparts.
