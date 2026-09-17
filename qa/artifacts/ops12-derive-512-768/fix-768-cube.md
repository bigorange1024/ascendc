# fix-768-cube — ML-KEM-768 cube-ntt Ops12 CPU+SIM

Date: 2026-09-17  
Logs: `qa/artifacts/ops12-derive-512-768/sim/fix-768-cube-*-{cpu,sim}.log`

## Per-op status

| Op | CPU | SIM | Tick | Root cause fixed / remaining |
|----|-----|-----|------|------------------------------|
| pke-keygen | PASS | PASS | 627919 | PackOnePoly brace (N/A); `NTT_BENCH=3`; kem-fixture golden; host `kPrfBatch=6`; **odd-bench AivSplit2/MergeKyber** (bench=3 dropped poly2) |
| pke-encrypt | FAIL | SKIP | — | Brace + NTT_BENCH + kem-fixture done; **c1 (960B) still all-zero**, c2 partial — encrypt compute/pack path |
| pke-decrypt | PASS | PASS | 493976 | Switched golden to `liboqs_kem_fixture --param 768`; `cross_backend` first line `liboqs` |
| kem-keygen | PASS | PASS | 769133 | Same as pke-keygen (fixture + odd-bench split) |
| kem-encaps | FAIL | SKIP | — | Same encrypt `c` failure (`K_max=0` but `c` wrong) |
| kem-decaps | FAIL | SKIP | — | Fixture+verify path fixed; device `K` still wrong (depends on re-encrypt) |

**Score: 3/6 PASS (cpu+sim), 3/6 FAIL (encrypt-family)**

## Fixes applied

1. **PackOnePoly brace** — already corrected in encrypt/encaps/decaps `enc_aiv_bodies.hpp` (extra `}` before `PipeBarrier` removed).
2. **`NTT_BENCH` default** — all cube `run.sh` use `${NTT_BENCH:-3}`; gen_data defaults + hard check `bench==K`.
3. **Oracle** — pke-keygen / pke-decrypt / kem-keygen / kem-decaps gen_data → `scripts/liboqs_kem_fixture.py --param 768` (slice `dk_pke=dk_kem[:1152]`); keep cube LUT inputs (`M4_*`, `gammas`, `tiling`, `mat_a/b`, …).
4. **Host Shake tiling** — `kPrfBatch`/`kPrfBytes`/`kSrcBytes` = 6 (was 8 → UB overflow abort).
5. **Odd-bench cube NTT** — `AivSplit2` / `AivMergeKyber` now use AIV0=`ceil(bench/2)`, AIV1=`floor(bench/2)` so bench=3 covers poly2 (evidence: dk poly0/1 matched, poly2 was zeros before fix).
6. **Decrypt verify** — accept `cross_backend` first line `liboqs`; decaps verify accepts `input/liboqs_fixture`.

## Remaining blocker (encrypt / encaps / decaps)

After odd-bench fix, **pke-encrypt** still fails:

- Host Alg.14 gate vs liboqs: `bad_bytes=0` (golden OK).
- Device `c.bin`: **c1 (û Compress₁₀, 960B) all-zero**; c2 has ~95/128 nonzero.
- Same failure mode on kem-encaps (`c` wrong, `K` matches FO).

Suspect: encrypt-only path (prep SampleNTT/CBD → matvec Âᵀ∘ŷ → INTT → pack d=10), not the shared cube-NTT split (keygen forward NTT now green). Next debug: dump mid `uOut`/`uHat` after INTT vs e1 add; confirm pack d=10 path sees nonzero `u`.

## Evidence commands

```bash
# PASS examples
rg 'SUCCESS' qa/artifacts/ops12-derive-512-768/sim/fix-768-cube-pke-keygen-{cpu,sim}.log
rg 'SUCCESS' qa/artifacts/ops12-derive-512-768/sim/fix-768-cube-kem-keygen-{cpu,sim}.log
rg 'SUCCESS' qa/artifacts/ops12-derive-512-768/sim/fix-768-cube-pke-decrypt-{cpu,sim}.log
```
