# AGENT_HANDOFF

**日期**：2026-10-20  
**分支**：`main`  
**机时**：**要用**（KeyGen/Verify V2 NPU lean + s 族采点未齐）

## ★ 本轮结论

FIPS205 SHAKE **两版实现**：V1=`MULTI_INST×BATCH` 吞吐；V2=`SLH_*_SHARD` 多核单用例延迟（禁 SyncAll）。

### Sign V2 NPU ΣTD @N35（vs 单核 ON）

| 参数 | ON (µs) | V2 N35 (µs) | Δ |
|------|--------:|------------:|--:|
| 128f | 351798 | **84341** | **−76%** |
| 192f | 647239 | **203338** | **−69%** |
| 256f | 1364817 | **364119** | **−73%** |

### 已落代码（stable）

- Sign：`SLH_SIGN_AUTH_SHARD` · 六参数（s 族大 workspace）
- KeyGen：`SLH_KEYGEN_LEAF_SHARD` · f 族 CPU PASS
- Verify：`SLH_VERIFY_WOTS_SHARD` · f 族 CPU PASS

纪要：`qa/2026-10/2026-10-20-stable-SHAKE-多核单用例-Sign-f族-NPU.md`

## ★ 下一刀

1. NPU lean：KeyGen/Verify V2 × f 族  
2. s 族 CPU+NPU 采点  
3. 写回 `qa/pqc_operators_perf.md` 延迟列

## ★ 机时纪律

首句「要用 / 不用了」。测完禁 keepalive。
