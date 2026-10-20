# AGENT_HANDOFF

**日期**：2026-10-20  
**分支**：`main` · tip `a5de967c`  
**机时**：**不用了**（WOTS_PK 全参数系列已齐；待用户下一讨论）

## ★ 本轮结论（讨论入口）

NPU 上 `XmssNode` 接 `WotsPkChainsFillBatch` 后，SHAKE **128/192/256** 整签均加速；**NPU 默认 ON**，CPU/SIM 仍 OFF。

| 树 | n / Len | NPU Sign N1K1 vs OFF |
|----|--------:|---------------------:|
| 128f | 16 / 35 | incubating **−15%** · stable **−11.5%** |
| 192f | 24 / 51 | **≈−4.2%**（inc = stable） |
| 256f | 32 / 67 | **≈−7.1%**（inc = stable） |

总览：[`qa/2026-10/2026-10-20-FIPS205-WOTS_PK批-全参数总结.md`](qa/2026-10/2026-10-20-FIPS205-WOTS_PK批-全参数总结.md)

## ★ 代码状态

- stable SHAKE-128/192/256 × f/s × KeyGen/Sign/Verify：已接线；192/256 已放开 `kN` 并对齐 `batch_k` tile=2  
- incubating Sign-128f/192f/256f：已接线且 NPU 默认 ON  

## ★ 可选下一刀（未开）

- auth shard → stable  
- A+B（WOTS_PK + auth shard）同机  
- `BATCH_INST` K>1 吞吐另案（勿与本系列混谈）

## ★ 机时纪律

首句「要用 / 不用了」。测完禁 keepalive。
