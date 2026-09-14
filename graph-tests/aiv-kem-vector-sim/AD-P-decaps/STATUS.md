# AD-P-decaps · STATUS

> 日期：2026-09-13  
> 结论：**PASS** — cpu + `SIM_DIRECT=1` sim；`K`≡liboqs max=0

## 1. 形态

| 项 | 内容 |
|----|------|
| 参数 | ML-KEM-1024（k=4,du=11,dv=5） |
| 形态 | `KERNEL_TYPE_AIV_ONLY`，blockDim=1，**单 launch** |
| 禁令 | 无 Cube / CrossCore / SoftSync |
| I/O | in: `dk_kem\|c`+LUT；out: `K[32]` |
| DEVICE | Decrypt + G(m′‖h) + Encrypt → c′ + J(z‖c) + cmov（Alg.18） |
| 权威 | `liboqs_kem_ref decaps`（SEED_D=20260619） |

## 2. 验收

```bash
bash run.sh -r cpu -v Ascend910B4
SIM_DIRECT=1 bash run.sh -r sim -v Ascend910B4
```

| 模式 | exit | max diff | tick / wall |
|------|------|----------|-------------|
| CPU | 0 | **K max=0** | wall≈4.888s |
| SIM | 0 | **K max=0** | **Total tick = 2511344**；wall≈519.190s |

日志：`/opt/cursor/artifacts/ad-p-{cpu,sim}.log`  
摘要：`/opt/cursor/artifacts/kg-dec-1launch-overnight/ad-p-{cpu,sim}.log`
