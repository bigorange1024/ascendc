# probe-f205-slhdsa-shake-device

**角色：AscendC 实验算子用例（非交付 / 非 `examples/`）**

FIPS 205 **SLH-DSA-SHAKE** 设备侧实验。目录名**不**嵌入参数组或单模式：

| 维度 | 如何选 | 说明 |
|------|--------|------|
| 参数组 | `SLH_PARAM` | 现行 `128s` / `128f`；后续 192/256 **仍用本目录**，扩 `include/slh_params.hpp` + `gen_data.py` |
| 模式 | `SLH_MODE` | `keygen` \| `wots` \| `sign` \| `verify` |
| 哈希族 | 目录中的 `shake` | 若将来做 SHA2 族，另开 `probe-f205-slhdsa-sha2-device/` |

| 模式 `SLH_MODE` | 含义 | 建议验收 |
|-----------------|------|----------|
| `keygen` | Alg.18 KeyGen_internal 全量 | **CPU**（liboqs golden） |
| `wots` | Alg.6 WOTS+ PKgen leaf0 砖块 | **CPU + SIM**（≈15min） |
| `sign` | Alg.19 Sign_internal | **CPU** / NPU lean ΣTD |
| `verify` | Alg.20 Verify_internal | **CPU + SIM** / NPU lean ΣTD |

哈希：设备 SHAKE256（字节安全吸收）。`ShakeT` 缓冲按 `len·n=560` 开（禁 528 溢栈）。

```bash
# 现行 128s/f
SLH_PARAM=128f SLH_MODE=keygen bash run.sh -r cpu -v Ascend910B4
SLH_PARAM=128s SLH_MODE=sign bash run.sh -r npu -v Ascend910B3   # 需 ASCENDC_CASE_SUPPORTS_NPU=1

# NPU lean ΣTD（整矩阵）
bash scripts/hidevlab/slhdsa_npu_lean_taskdur.sh
```

**不做**：incubating/stable 交付；用 host wall_sec 冒充性能（性能见 msprof Σ Task Duration）。

**旧名**：`probe-f205-slhdsa-shake128-keygen-device`（2026-10-08 重命名；二进制现为 `slhdsa_shake_{cpu,npu}`）。  
Host liboqs smoke 已闲置：[`../history/probe-f205-slhdsa-shake-host/`](../history/probe-f205-slhdsa-shake-host/)。
