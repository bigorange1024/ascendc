# incubating NTT — CPU/SIM PASS summary (2026-09-16)
| exp | mode | result | notes |
|-----|------|--------|-------|
| cann-mix | cpu | PASS | error ratio 0.0000; wall≈0.825s |
| cann-mix | sim | PASS | Total tick **11032**; wall≈2.441s |
| aiv-only | cpu | PASS | dst≡golden 256 int32; wall≈1.037s |
| aiv-only | sim | PASS | Total tick **7820**; wall≈1.449s |

Self-contained under `examples/incubating/ml-kem/ml-kem-1024/`; no `thirdparty/`/`graph-tests/` compile deps.

## Log excerpts

### `ntt-cann-cpu.log`
```
[SUCCESS][AIC_0][pid 1274662] exit success!
[SUCCESS][AIV_0][pid 1274663] exit success!
[SUCCESS][AIV_1][pid 1274664] exit success!
[wall_sec] 0.825
[kernel-run-timeout] wall_sec=0.825 budget=120s rc=0 bin=ascendc_kernels_bbit
error ratio: 0.0000, tolerance: 0.0000
test pass
[SUCCESS] EN01-kem256-ntt-port (cpu) kernel exit=0 + golden match
```

### `ntt-cann-sim.log`
```
[INFO] Total tick: 11032
[wall_sec] 2.441
[kernel-run-timeout] wall_sec=2.441 budget=600s rc=0 bin=ascendc_kernels_bbit
error ratio: 0.0000, tolerance: 0.0000
test pass
[SUCCESS] EN01-kem256-ntt-port (sim) kernel exit=0 + golden match
```

### `ntt-aiv-cpu.log`
```
[AV01] seed=1 wrote src/roots/indices + golden; q=3329 n=256
[SUCCESS][CORE_0][pid 1273430] exit success!
[wall_sec] 1.037
[kernel-run-timeout] wall_sec=1.037 budget=60s rc=0 bin=ascendc_kernels_bbit
[PASS] AV01 dst ≡ golden (256 int32)
[SUCCESS] AV01-single-aiv-mlkem-ntt (cpu)
```

### `ntt-aiv-sim.log`
```
[AV01] seed=1 wrote src/roots/indices + golden; q=3329 n=256
[INFO] Total tick: 7820
[wall_sec] 1.449
[kernel-run-timeout] wall_sec=1.449 budget=300s rc=0 bin=ascendc_kernels_bbit
[PASS] AV01 dst ≡ golden (256 int32)
[SUCCESS] AV01-single-aiv-mlkem-ntt (sim)
```
