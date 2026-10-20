# 2026-10-20 · WOTS leaf0 多 AIV chain 分片 · NPU

## 命题

把 P2a「独立短哈希多核切开」接到 **WOTS+ leaf0**（35 条 chain × (PRF+15×F)）。

| 项 | 值 |
|----|-----|
| 探针 | `wots_leaf0_shard` · ProcessInline 批 F（与 `wots_leaf0` 同路径） |
| 机 | CANNLab Ascend910B3 · tip `7441a95e` |
| stamp | `wots_leaf0_shard_npu_20261020T030106Z` |
| 口径 | ΣTD ← msprof；leaf0/s=1e6/ΣTD；~HashF/s≈560/ΣTD；η=ΣTD(N1)/ΣTD(N)；禁 wall |

## 工程注记

- OneShot 长吸收曾触发 ccec `Cannot select i64 bswap` → 改走 **ProcessInline**（已能上板的 `wots_leaf0` 路径）。  
- 对拍 `kGoldenChains`（无 SyncAll/T；PK 由链终值蕴含）。  
- pass 落盘：`WriteCorePassSlot32`。

## 结果

| tag | N | corr | ΣTD (µs) | η | leaf0/s | ~HashF/s |
|-----|--:|------|---------:|--:|--------:|---------:|
| pi_n1（旧 ProcessInline 全量） | 1 | PASS | 1706.300 | — | 586 | 3.29e5 |
| shard_n1 | 1 | PASS | 1754.740 | 1.000 | 570 | 3.20e5 |
| shard_n5 | 5 | PASS | 364.500 | **4.81** | 2743 | 1.54e6 |
| shard_n7 | 7 | PASS | 264.740 | **6.63** | 3777 | 2.12e6 |
| shard_n35 | 35 | PASS | 113.560 | **15.45** | **8806** | **4.94e6** |

corePass：N=5/7/35 全 1。

## 读数

- **业务核上 P2a 模型成立**：WOTS leaf0 多核分 chain 有真加速。  
- 比纯 Bridge 短哈希（P2a η≈4.5 @N=7）**更高 η**——每条 chain 工作量大（16 次 F 级哈希），启动开销占比更低。  
- N=35（一路一核）η≈15.5，leaf0/s≈8.8k。  
- shard_n1 ≈ pi_n1：OneShot 已弃，同为 ProcessInline，量级一致。

## 复现

```bash
ROOT=/mnt/workspace/ascendc SOC_VERSION=Ascend910B3 ASCENDC_CASE_SUPPORTS_NPU=1 \
  NS_SHARD="1 5 7 35" RUN_PI_BASELINE=1 \
  bash scripts/hidevlab/wots_leaf0_shard_npu_lean.sh
```

原始：`/opt/cursor/artifacts/wots_leaf0_shard_npu/`

## 下一刀

- FORS 同层叶子分片（预期更好传）  
- 203/204 找同类独立批  
- 端到端 Sign 稀释另开（本轮只钉 leaf0）
