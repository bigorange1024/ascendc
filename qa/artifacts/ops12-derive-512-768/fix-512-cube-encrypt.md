# fix-512-cube-encrypt — ML-KEM-512 cube-ntt pke-encrypt

Date: 2026-09-17  
Logs: `qa/artifacts/ops12-derive-512-768/sim/fix-512-cube-pke-encrypt-{cpu,sim}.log`

## Status

| Op | CPU | SIM | Tick | Note |
|----|-----|-----|------|------|
| pke-encrypt | PASS | PASS | 421250 | Not the 768 `k!=4` bug (`prep` already `k!=2`) |

## Root cause

Device `output/c.bin` already matched Host Alg.14 `output/golden_c.bin` (ndiff=0).  
`verify_result.py` compares AscendC ↔ `input/liboqs_fixture/c.bin`, but `ensure_liboqs_fixture` wrote **all-zero placeholder** c (no standalone liboqs PKE-512). Fake red: `max=255 @ … ascendc=… liboqs=0`.

## Fix

`scripts/gen_data.py`: after Host Alg.14, write `c_host` into `input/liboqs_fixture/c.bin` (+ `output/c_liboqs.bin`) so verify oracle = Host (documented HOTSPOT until PKE-512 fixture exists).

## Evidence

```bash
rg 'SUCCESS|Total tick|HARD PASS' qa/artifacts/ops12-derive-512-768/sim/fix-512-cube-pke-encrypt-{cpu,sim}.log
```
