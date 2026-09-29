# probe-f203-cube-multi-inst-kem-encaps-k3

T23 · cube-ntt 多实例 **KEM.Encaps**（ML-KEM-768）。

- 源：stable cube-ntt encaps（只复制，不改 stable）
- `MULTI_INST=N` → `blockDim=N`，每 AIC 一份完整 Encaps
- 共享 LUT：`M4_ntt` / `M4_intt` / `gammas`；per-instance：`ek|m|c|K` 与中间 GM

```bash
MULTI_INST=2 bash run.sh -r cpu -v Ascend910B4
SIM_DIRECT=1 MULTI_INST=2 bash run.sh -r sim -v Ascend910B4
```
