# AK-G-pke-keygen · STATUS

> 日期：2026-09-13  
> 结论：**PASS** — cpu + `SIM_DIRECT=1` sim；`ek_pke`/`dk_pke`≡liboqs max=0

## 1. 形态

| 项 | 内容 |
|----|------|
| 参数 | ML-KEM-1024（k=4,η1=2） |
| 形态 | `KERNEL_TYPE_AIV_ONLY`，blockDim=1，**单 launch** |
| 禁令 | 无 Cube / CrossCore / SoftSync |
| I/O | in: `d[32]`+LUT；out: `ek_pke[1568]\|dk_pke[1536]` |
| DEVICE | G / SampleNTT / CBD / NTT / Â∘ŝ+ê / ByteEncode₁₂ |
| 权威 | `liboqs_pke_ref keygen`（SEED_D=20260619） |

## 2. 验收

```bash
bash run.sh -r cpu -v Ascend910B4
SIM_DIRECT=1 bash run.sh -r sim -v Ascend910B4
```

| 模式 | exit | max diff | tick / wall |
|------|------|----------|-------------|
| CPU | 0 | **ek/dk max=0** | wall≈2.4s |
| SIM | 0 | **ek/dk max=0** | **Total tick = 1276261**；wall≈220s |

日志：`/opt/cursor/artifacts/ak-g-sim.log`
