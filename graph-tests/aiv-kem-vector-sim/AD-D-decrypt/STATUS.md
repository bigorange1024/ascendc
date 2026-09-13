# AD-D-decrypt · STATUS

> 日期：2026-09-13  
> 结论：**PASS** — cpu + `SIM_DIRECT=1` sim；`m`≡liboqs max=0

## 1. 形态

| 项 | 内容 |
|----|------|
| 参数 | ML-KEM-1024（k=4,du=11,dv=5） |
| 形态 | `KERNEL_TYPE_AIV_ONLY`，blockDim=1，**单 launch** |
| 禁令 | 无 Cube / CrossCore / SoftSync |
| I/O | in: `dk_pke\|c`+LUT；out: `m[32]` |
| DEVICE | ByteDecode₁₂ / Decode+Decompress / NTT / basemul / INTT / Compress₁ |
| 权威 | `liboqs_pke_ref` fixture m（SEED_D=20260619） |

## 2. 验收

| 模式 | exit | max diff | tick / wall |
|------|------|----------|-------------|
| CPU | 0 | **m max=0** | wall≈2.2s |
| SIM | 0 | **m max=0** | **Total tick = 456623**；wall≈101s |

日志：`/opt/cursor/artifacts/ad-d-{cpu,sim}.log`
