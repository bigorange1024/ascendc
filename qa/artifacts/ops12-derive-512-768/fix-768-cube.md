# fix-768-cube — ML-KEM-768 cube-ntt Ops12 CPU+SIM

Date: 2026-09-17  
Logs: `qa/artifacts/ops12-derive-512-768/sim/fix-768-cube-*-{cpu,sim}*.log`

## Per-op status

| Op | CPU | SIM | Tick | Root cause fixed / remaining |
|----|-----|-----|------|------------------------------|
| pke-keygen | PASS | PASS | 627919 | PackOnePoly brace (N/A); `NTT_BENCH=3`; kem-fixture golden; host `kPrfBatch=6`; **odd-bench AivSplit2/MergeKyber** (bench=3 dropped poly2) |
| pke-encrypt | PASS | PASS | 657095 | **`EncPrepPhaseBody` 仍 `k!=4` 门禁** → SampleNTT/CBD 空返回；改 `k!=3` |
| pke-decrypt | PASS | PASS | 493976 | Switched golden to `liboqs_kem_fixture --param 768`; `cross_backend` first line `liboqs` |
| kem-keygen | PASS | PASS | 769133 | Same as pke-keygen (fixture + odd-bench split) |
| kem-encaps | PASS | PASS | 725529 | Same prep `k!=3` fix |
| kem-decaps | PASS | PASS | 1235979 | prep `k!=3` + **`kHOff`/`kZOff` 仍 1024 值 3104/3136** → 改 2336/2368 |

**Score: 6/6 PASS (cpu+sim)**

## Fixes applied

1. **PackOnePoly brace** — already corrected in encrypt/encaps/decaps `enc_aiv_bodies.hpp` (extra `}` before `PipeBarrier` removed).
2. **`NTT_BENCH` default** — all cube `run.sh` use `${NTT_BENCH:-3}`; gen_data defaults + hard check `bench==K`.
3. **Oracle** — pke-keygen / pke-decrypt / kem-keygen / kem-decaps gen_data → `scripts/liboqs_kem_fixture.py --param 768` (slice `dk_pke=dk_kem[:1152]`); keep cube LUT inputs (`M4_*`, `gammas`, `tiling`, `mat_a/b`, …).
4. **Host Shake tiling** — `kPrfBatch`/`kPrfBytes`/`kSrcBytes` = 6 (was 8 → UB overflow abort).
5. **Odd-bench cube NTT** — `AivSplit2` / `AivMergeKyber` now use AIV0=`ceil(bench/2)`, AIV1=`floor(bench/2)` so bench=3 covers poly2 (evidence: dk poly0/1 matched, poly2 was zeros before fix).
6. **Decrypt verify** — accept `cross_backend` first line `liboqs`; decaps verify accepts `input/liboqs_fixture`.
7. **Encrypt prep k gate (2026-09-17)** — `enc_prep_phase.hpp`：`if (k != 4 …)` → `k != 3`（pke-encrypt / kem-encaps / kem-decaps 三处）。
8. **Decaps dk FO offsets (2026-09-17)** — `kHOff=2336`、`kZOff=2368`（768：`dk_pke‖ek‖h‖z` = 1152+1184+32+32）。

## Runtime evidence (encrypt c1 all-zero)

After odd-bench fix, device `c.bin` still had **c1=960B all-zero**; **c2 == μ-only** ByteEncode₄(Compress₄(Decompress₁(m))) exactly (95 nonzero, byte-identical). That means DecodeEk + μ embed ran, but **Â / y / e1 / e2 never contributed** → `EncPrepPhaseBody` early-return.

Root: retarget from 1024 left `if (k != 4 || …) return;` while host passes `k=3`.

## Evidence commands

```bash
rg 'SUCCESS' qa/artifacts/ops12-derive-512-768/sim/fix-768-cube-pke-encrypt-{cpu,sim}-retry.log
rg 'SUCCESS' qa/artifacts/ops12-derive-512-768/sim/fix-768-cube-kem-encaps-{cpu,sim}-retry.log
rg 'SUCCESS' qa/artifacts/ops12-derive-512-768/sim/fix-768-cube-kem-decaps-{cpu,sim}-retry.log
rg 'Total tick' qa/artifacts/ops12-derive-512-768/sim/fix-768-cube-*-sim-retry.log
```
