# probe-f205-slhdsa-shake128-keygen-device

**角色：AscendC 实验算子用例（非交付 / 非 `examples/`）**

FIPS 205 **SLH-DSA-SHAKE-128s / 128f** 设备侧实验：

| 模式 `SLH_MODE` | 含义 | 建议验收 |
|-----------------|------|----------|
| `keygen` | Alg.18 KeyGen_internal 全量 | **CPU**（liboqs golden） |
| `wots` | Alg.6 WOTS+ PKgen leaf0 砖块 | **CPU + SIM**（≈15min） |
| `sign` | Alg.19 Sign_internal | **CPU**（σ 128s=7856 / 128f=17088） |
| `verify` | Alg.20 Verify_internal | **CPU + SIM**（128s≈56min / 128f≈2.1h） |

哈希：设备 SHAKE256（字节安全吸收，避免 SIM 未对齐 u64 错数）。`ShakeT` 缓冲按 `len·n=560` 开（禁 528 溢栈）。

```bash
# KeyGen 全量（CPU）
SLH_PARAM=128f SLH_MODE=keygen bash run.sh -r cpu -v Ascend910B4
SLH_PARAM=128s SLH_MODE=keygen bash run.sh -r cpu -v Ascend910B4

# WOTS 砖块（CPU + SIM）
SLH_PARAM=128f SLH_MODE=wots bash run.sh -r cpu -v Ascend910B4
SLH_PARAM=128f SLH_MODE=wots KERNEL_COMPUTE_BUDGET_SEC=1500 bash run.sh -r sim -v Ascend910B4

# Sign / Verify（CPU）
SLH_PARAM=128f SLH_MODE=sign bash run.sh -r cpu -v Ascend910B4
SLH_PARAM=128f SLH_MODE=verify bash run.sh -r cpu -v Ascend910B4
SLH_PARAM=128s SLH_MODE=sign bash run.sh -r cpu -v Ascend910B4
SLH_PARAM=128s SLH_MODE=verify bash run.sh -r cpu -v Ascend910B4

# Verify SIM（预算建议 ≥10800）
SLH_PARAM=128s SLH_MODE=verify KERNEL_COMPUTE_BUDGET_SEC=10800 bash run.sh -r sim -v Ascend910B4
SLH_PARAM=128f SLH_MODE=verify KERNEL_COMPUTE_BUDGET_SEC=10800 bash run.sh -r sim -v Ascend910B4
```

**快慢**：CPU 亚秒；Verify SIM 实测 128s≈56min（tick **12299918**）/ 128f≈2.1h（tick **34962909**）。Sign SIM 未跑（估远重于 Verify）。

**不做**：incubating/stable 交付、NPU 性能卡。
