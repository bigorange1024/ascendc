# stable Ops12 Part A SIM (2026-09-17)

- gate: SIM_DIRECT=1 vs liboqs same inputs
- pass=12 fail=0 total=12

```
id        route     op           status  tick     max  rc  log
kg-cube   cube-ntt  pke-keygen   PASS    1025785  0    0   /opt/cursor/artifacts/stable-ops12-sim-20260917/kg-cube.log
enc-cube  cube-ntt  pke-encrypt  PASS    1004762  0    0   /opt/cursor/artifacts/stable-ops12-sim-20260917/enc-cube.log
dec-cube  cube-ntt  pke-decrypt  PASS    624690   -    0   /opt/cursor/artifacts/stable-ops12-sim-20260917/dec-cube.log
kk-cube   cube-ntt  kem-keygen   PASS    1207416  0    0   /opt/cursor/artifacts/stable-ops12-sim-20260917/kk-cube.log
ep-cube   cube-ntt  kem-encaps   PASS    1070149  0    0   /opt/cursor/artifacts/stable-ops12-sim-20260917/ep-cube.log
dp-cube   cube-ntt  kem-decaps   PASS    1746413  0    0   /opt/cursor/artifacts/stable-ops12-sim-20260917/dp-cube.log
kg-aiv    aiv-ntt   pke-keygen   PASS    1275936  0    0   /opt/cursor/artifacts/stable-ops12-sim-20260917/kg-aiv.log
enc-aiv   aiv-ntt   pke-encrypt  PASS    1885255  0    0   /opt/cursor/artifacts/stable-ops12-sim-20260917/enc-aiv.log
dec-aiv   aiv-ntt   pke-decrypt  PASS    456824   0    0   /opt/cursor/artifacts/stable-ops12-sim-20260917/dec-aiv.log
kk-aiv    aiv-ntt   kem-keygen   PASS    1358182  0    0   /opt/cursor/artifacts/stable-ops12-sim-20260917/kk-aiv.log
ep-aiv    aiv-ntt   kem-encaps   PASS    1977641  0    0   /opt/cursor/artifacts/stable-ops12-sim-20260917/ep-aiv.log
dp-aiv    aiv-ntt   kem-decaps   PASS    2511451  0    0   /opt/cursor/artifacts/stable-ops12-sim-20260917/dp-aiv.log
```
