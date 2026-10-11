# 2026-10-11 — SLH-DSA-SHA2 HashF Bridge · NPU lean ΣTD（六参数 × batch=1/35）

关键字：**6 参数** · **统一 batch=35** · **单核 1 AIV** · HashF（ADRSc + state_seeded）· **ΣTD 禁 wall_sec** · **12/12 PASS**

## 机时 / 探针

| 项 | 值 |
|----|-----|
| 主机 | HiDevLab `hidevlab-npu` · Ascend910B4 · `ASCEND_DEVICE_ID=0` |
| 探针 | `ascendc-tests/probe-f205-slhdsa-sha2-hash-batch` |
| 脚本 | `scripts/hidevlab/sha2_hash_batch_npu_lean_taskdur.sh` |
| stamp | `sha2_hash_batch_npu_lean_20261011T035835Z` |
| 远端 | `/workspace/user_data/sha2_hash_batch_npu_lean_20261011T035835Z/` |
| TSV | [`artifacts-sha2-hash-batch-npu-lean-summary.tsv`](artifacts-sha2-hash-batch-npu-lean-summary.tsv) |
| 口径 | Σ Task Duration（µs）← msprof `op_summary*.csv`；ops/s = 1e6/ΣTD；**禁 wall_sec** |

## 正确性

| 环境 | batch=1 | batch=35 | Golden |
|------|:-------:|:--------:|--------|
| NPU | 六组 **PASS** | 六组 **PASS** | device 自检 + **liboqs** `h_f` + hashlib（后补对拍见 vs-liboqs 专文） |

`SHA2_HASH_BATCH_LEAN_DONE pass=12 fail=0`

## NPU ΣTD 表

| 参数组 | n | 单用例 batch=1 ΣTD (µs) | ops/s | Batch batch=35 ΣTD (µs) | ops/s |
|--------|--:|------------------------:|------:|------------------------:|------:|
| SHA2-128s | 16 | **9.100** | 109890 | **199.424** | 5014 |
| SHA2-128f | 16 | **9.061** | 110363 | **199.484** | 5013 |
| SHA2-192s | 24 | **11.421** | 87558 | **267.866** | 3733 |
| SHA2-192f | 24 | **11.181** | 89437 | **268.105** | 3730 |
| SHA2-256s | 32 | **14.380** | 69541 | **362.287** | 2760 |
| SHA2-256f | 32 | **14.301** | 69925 | **361.787** | 2764 |

## 与 SIM ticks 对照（方向）

SIM Total tick 见 [`2026-10-11-SLH-DSA-SHA2六参数单核OneShot矩阵.md`](2026-10-11-SLH-DSA-SHA2六参数单核OneShot矩阵.md)。

| 观察 | SIM | NPU |
|------|-----|-----|
| s/f 成对接近 | 是 | **是**（同 n） |
| n↑ → 耗时↑ | 是 | **是** |
| Batch≈35×单条量级 | 是（含固定开销） | **是**（128：199/9.1≈21.9；256：362/14.3≈25.3，摊销更好） |

## 读数备注

1. 实现仍是 **1 AIV · N× `Fips205Sha2::HashF`**（与 SIM 锁定一致）。  
2. 对照 toy SHA2 B0@batch35 ΣTD≈112 µs（短消息）：本探针 HashF 含 ADRSc + state_seeded 首块，128×35≈199 µs，合理偏高。  
3. **ops/s 为整次 kernel 吞吐**（batch=35 时一次 launch 产出 35 条），勿与「每条 HashF」混读。  
4. 未采 `probe-f205-slhdsa-sha2-device` 端到端 NPU lean（可另开）。

## 复现

```bash
# 人侧 READY 后（Agent 侧需 userspace Tailscale + SOCKS 1055）
export TS_SOCK=$HOME/.tailscale-agent/run/tailscaled.sock
export HIDEVLAB_SOCKS=127.0.0.1:1055
bash scripts/hidevlab/agent_connect.sh --probe
bash scripts/hidevlab/sync_paths.sh \
  ascendc-tests/probe-f205-slhdsa-sha2-hash-batch \
  library/shared/sha2_kernel scripts/hidevlab \
  scripts/runtime_env.sh scripts/npu_device_map.sh scripts/kernel-run-timeout.sh
bash scripts/hidevlab/agent_connect.sh --exec '
  source /usr/local/Ascend/cann/set_env.sh
  export ASCEND_DEVICE_ID=0 ASCENDC_CASE_SUPPORTS_NPU=1 CANNLAB=1 HIDEVLAB=1
  export SOC_VERSION=Ascend910B4
  cd /workspace/ascendc && bash scripts/hidevlab/sha2_hash_batch_npu_lean_taskdur.sh
'
```

## 未 commit / 未 push
