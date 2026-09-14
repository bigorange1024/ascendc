# Ops12 cleanup round2

- When: 2026-09-14T05:25Z
- Scope: 12 ops + EN15/EP06 2-launch siblings

## Removed
- `build/`, `out/`, root `ascendc_kernels_bbit`
- `sim_log/` (instr/dcache dumps)
- obsolete fixture `coins.bin` / `seed_d.bin` on 1-launch trees
- runtime `output/` except `golden_*` / `cross_backend.txt`
- repo-root `gt-kk07` symlink

## Size
- Before (12 + EN15/EP06): ~7.5 GiB
- After wipe (12 ops sources+inputs+goldens): ~5 MiB
- AD-D after smoke rebuild: 16 MiB total; `sim_log` 72 KiB; **0** `.dump` left

## Invalid refs fixed
- Alg.19 → Alg.16 (AK-K)
- Alg.21 → Alg.18 (DP07 / AD-P)

## Prevention
- `scripts/camodel_sim_log.sh`: `camodel_sim_purge_heavy` after source/collect
- Override: `KEEP_SIM_DUMPS=1` (see script)
- `graph-tests/OPS12-RUNBOOK.md` cleanup section

## Smoke
- AD-D after wipe: rebuild + SIM **PASS**, Total tick=`456653`, m≡liboqs max=0
- Auto-purged 288 dump files post-run
