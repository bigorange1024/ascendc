# 2026-10-09 — ProcessInline 批 vs OneShot 公平对照

关键字：**公平基线** · Bridge/FORS · OneShot 全面更快（SIM）

## 方法

在 `probe-f205-slhdsa-shake-hash-batch` 增加：

- `SLH_PROBE=bridge_oneshot`：同用例逐条栈上 `Shake256`（对齐 device OneShot）
- `SLH_PROBE=fors_leaves_oneshot`：k 路 PRF+F 全 OneShot

同日独占 camodel · Ascend910B4 · Total tick。

## 结果

| 路径 | Total tick | vs OneShot |
|------|-----------:|-----------:|
| Bridge OneShot×35 | **236207** | 1× |
| Bridge ProcessInline batch=35 | 245514 | **1.039×（+3.9% 更慢）** |
| FORS OneShot（66 hashes） | **361721** | 1× |
| FORS ProcessInline batch | 430683 | **1.191×（+19.1% 更慢）** |
| FORS ProcessInline serial | 512803 | 1.418× |

同族摊销仍在：FORS PI-batch vs PI-serial ≈ **+16%**（与 E4 一致）。  
**相对 OneShot：PI 批全面更慢。**

日志：`fair-bridge-*.log` · `fair-fors-*.log` · 汇总 `fair-oneshot-vs-pi.md`

## 结论

1. E1「1.77×」只说明 **减少 ProcessInline 调用次数** 有摊销，**不能**说明快过 OneShot。  
2. E4「+16%」同理（PI vs PI）。  
3. 现行 device 标量 OneShot 路径在 SIM 上就是更优默认；挂 ProcessInline 批目前是正确性实验，不是 SIM 加速。  
4. 真加速需：降 `ProcessOne` 单条成本（向 OneShot 的 uint64 吸收靠拢），或 **NPU ΣTD** 重测（SIM 税≠真机）。

## CT

不关 SIGN-VEC；修订性能叙事。`SLH_WOTS_PK_BATCH`：**SIM/CPU 默认 OFF**（本对照成立）；**NPU（128/192/256）默认 ON**（2026-10-20 修订，见全参数总结）。
