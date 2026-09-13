# AD-P-decaps · STATUS

> 日期：2026-09-13  
> 结论：**WIP** — 单 AIV / launch=1 / Alg.21；**cpu PASS**；SIM **待刷新**（未报 PASS）

## 1. 形态

| 项 | 内容 |
|----|------|
| I/O | in: `dk_kem\|c`+LUT；out: `K[32]` |
| DEVICE | Decrypt + G(m′‖h) + Encrypt → c′ + J(z‖c) + cmov |
| 权威 | `liboqs_kem_ref decaps`（SEED_D=20260619） |
| 形态 | `KERNEL_TYPE_AIV_ONLY`，blockDim=1，Host launch=1；禁 Cube/CrossCore |

## 2. 验收（审计 2026-09-13）

| 模式 | 结果 | 证据 |
|------|------|------|
| CPU | **PASS** K max=0；wall≈4.888s | `/opt/cursor/artifacts/ad-p-cpu.log` |
| SIM | **WIP** / 待刷新 | `/opt/cursor/artifacts/ad-p-sim.log`：已编过、kernel 在跑；**尚无** SUCCESS/tick 收口 |

```bash
bash run.sh -r cpu -v Ascend910B4
SIM_DIRECT=1 bash run.sh -r sim -v Ascend910B4
```
