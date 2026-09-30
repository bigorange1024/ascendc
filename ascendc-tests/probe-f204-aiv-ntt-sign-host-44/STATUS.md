# STATUS — probe-f204-aiv-ntt-sign-host-44

| 项 | 值 |
|----|-----|
| 能力 id | `C-DSA44-SIGN-INTERNAL`（Host 波） |
| 参数 | σ=2420 · sk=2560 · ĉ=32 · ACVP tg8(det)+tg20(hedged)×30 |
| Host | **PASS**（`bash run.sh` · 2026-09-30） |
| 证据 | `/opt/cursor/artifacts/sign-host-44.log` |
| 顶层 tests_ok | **true**（Host+Device 齐；见 `probe-f204-aiv-ntt-sign-device-44`） |
| 升 Γ | 否 |
| 禁令 | 未改 `f204_sign_internal`（87）/ `_65` |

更新：2026-09-30
