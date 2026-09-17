# Agent C — ml-kem-768/cube-ntt ×6 — DONE

- agent: bc-ccaa44d4-efc6-511c-9c0f-9d6f8776fde7
- dirs: 6 exp-*-cube-ntt-k3 + INDEX; customspec present
- tests: none

## SIM watchlist
1. Vendor dirs still named *-k4 / f203_a_hat16_* (constants retargeted)
2. SamplePolyCbd2Batch8* names vs ROWS=6 body
3. PKE liboqs still 1024-only fixture/ref — TODO-768
4. library/shared/f203_kem_ref/kem_ref.py hardcodes 1024 sizes (shared; may break Encaps/Decaps golden)
5. Alg7 ROM numeric 1536/1568 index data
6. CBD AIV split {0,1,3}/{2,4,5} needs NTT/MMAD re-validation
7. Possible residual k=4 tiling/MMAD geometry
