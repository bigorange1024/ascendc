# AGENT_HANDOFF

**日期**：2026-10-20  
**分支**：`main` · tip `6ac4aca5`  
**机时**：**要用**（SHA2 六参数 V2 多核单用例未做）

## ★ 本轮结论

SHAKE **6×3=18** 算子 V2 多核单用例已全部上 NPU（对照 V1 吞吐版）：

| 算子 | 开关 | N35 相对 ON（六参数） |
|------|------|----------------------|
| Sign | `SLH_SIGN_AUTH_SHARD` | −62%~−86% |
| KeyGen | `SLH_KEYGEN_LEAF_SHARD` | **−94%~−95%** |
| Verify | `SLH_VERIFY_WOTS_SHARD` | −78%~−84% |

全文表：`qa/2026-10/2026-10-20-stable-SHAKE-多核单用例-全矩阵-NPU.md`

## ★ 下一刀

1. SHA2 六参数 × KG/Sign/Ver 同协议 V2（Host shard，禁 SyncAll）+ NPU ΣTD  
2. 写回 `qa/pqc_operators_perf.md` 延迟列  

## ★ 机时纪律

首句「要用 / 不用了」。测完禁 keepalive。
