# Agent A — ml-kem-512/cube-ntt ×6 — DONE

- agent: bc-7ce7fcb7-18f5-515b-ae8f-2c9d3526abf2
- dirs: 6 + INDEX + customspec
- tests: none

## CRITICAL before SIM
1. KeyGen still CBD η2 path (ETA=2, PRF 128) — need η1=3 / PRF 192 for 512
2. CBD P2 row tables still k=4 shards {0,1,4,5}/{2,3,6,7}
3. Vendor names *-k4 / a_hat16_*
4. No liboqs_pke_ref-512
