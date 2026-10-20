# 2026-10-20 · FORS leaves 同层多 AIV 分片 · NPU

## 命题

把 P2a / WOTS leaf0 分片模型接到 **FORS 同层 k 路叶子**（128f：k=33 × (PRF+F)）。

| 项 | 值 |
|----|-----|
| 探针 | `fors_leaves_shard` · ProcessInline 批 PRF+F（与 `fors_leaves` 同路径） |
| 机 | CANNLab Ascend910B3 · tip `366fdb02` |
| stamp | `fors_leaves_shard_npu_20261020T034843Z` |
| 口径 | ΣTD ← msprof；fors_batch/s=1e6/ΣTD；~HashF/s≈66/ΣTD；η=ΣTD(N1)/ΣTD(N)；禁 wall |

## 工程注记

- 树下标 stride：`t = bid, bid+N, …`；空核 `localN=0` → pass=1（无工作）。  
- 对拍 `kGoldenLeaves`；pass 落盘 `WriteCorePassSlot32`；无 SyncAll。  
- CPU 冒烟 MI∈{1,5,7,33} corePass 全 1。

## 结果

| tag | N | corr | ΣTD (µs) | η | fors_batch/s | ~HashF/s |
|-----|--:|------|---------:|--:|-------------:|---------:|
| base_n1（`fors_leaves`） | 1 | PASS | 212.080 | — | 4715 | 3.11e5 |
| shard_n1 | 1 | PASS | 210.800 | 1.000 | 4744 | 3.13e5 |
| shard_n5 | 5 | PASS | 51.380 | **4.10** | 19463 | 1.28e6 |
| shard_n7 | 7 | PASS | 40.100 | **5.26** | 24938 | 1.65e6 |
| shard_n33 | 33 | PASS | 27.960 | **7.54** | **35765** | **2.36e6** |

corePass：N=5/7/33 全 1。

## 读数

- **业务核上同层分片成立**：FORS 叶子多核有真加速。  
- shard_n1 ≈ base_n1：同 ProcessInline，量级一致。  
- 相对 WOTS leaf0（N=35 η≈15.5）：FORS 每核工作更轻（仅 PRF+F），高 N 时启动开销占比更大 → N=33 η≈7.5 仍健康但低于 WOTS。  
- N=7 η≈5.26，与 P2a Bridge（η≈4.5）同量级偏上。

## 复现

```bash
ROOT=/mnt/workspace/ascendc SOC_VERSION=Ascend910B3 ASCENDC_CASE_SUPPORTS_NPU=1 \
  NS_SHARD="1 5 7 33" RUN_BASELINE=1 \
  bash scripts/hidevlab/fors_leaves_shard_npu_lean.sh
```

原始：`/opt/cursor/artifacts/fors_leaves_shard_npu/` · 远端 `/mnt/workspace/user_data/fors_leaves_shard_npu_20261020T034843Z`

## 下一刀

- 203/204 找同类独立批摸底  
- 端到端 Sign 稀释另开（本轮只钉 FORS 同层叶子）
