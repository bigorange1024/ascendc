# STATUS — probe-f204-aiv-ntt-verify-device

| 项 | 值 |
|----|-----|
| capability | `C-DSA87-VERIFY-INTERNAL` · Device 1-launch · **scalar NTT bring-up** |
| Launch | **1** · `AIV_ONLY` · `blockDim=1` · GM path |
| `VERIFY_NTT` | 默认 **`scalar`**；`aiv` 预留（须拷 `aiv_ntt_fwd.hpp`） |
| CPU | **PASS** · accept tg12 **tc169** · reject **tc166**（2026-09-29） |
| SIM | **PASS** · accept tc169 · Total tick **5477495** · wall ≈755s（2026-09-29） |
| 向量 | ACVP sigVer tg12 · `VERIFY_TC=accept\|reject` |
| 升 Γ / incubating | 否 |
| 缺口 | Gather aiv-ntt 未嵌（V3）；点积标量；SIM reject 未单跑 |

## 实现要点

- unpack_pk / unpack_sig（含强 EUF hint 检查）→ chknorm(z) → tr=H(pk) · mu=H(tr‖M')
- SampleInBall → NTT(c) · ExpandA on-the-fly · NTT(z) · w=Aẑ − ĉ·NTT(t1≪D) → reduce·INTT·caddq·use_hint · pack_w1 · H(mu‖w1) ≟ c̃
- 热 poly 本地 `int32[256]`；禁 `__gm__` 原地 RMW

更新：2026-09-29
