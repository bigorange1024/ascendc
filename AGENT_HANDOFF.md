# AGENT_HANDOFF

**日期**：2026-10-20  
**分支**：`main` · tip `97bf64bf`  
**机时**：**要用**（s 族 Sign/KeyGen/Verify NPU lean 未齐）

## ★ 本轮结论

SHAKE **f 族** 18 算子里的 **Sign/KeyGen/Verify ×3 参数** V2 多核单用例已上 NPU，对照 V1 吞吐版：

| 算子 | 开关 | N35 相对 ON |
|------|------|-------------|
| Sign | `SLH_SIGN_AUTH_SHARD` | −69%~−76% |
| KeyGen | `SLH_KEYGEN_LEAF_SHARD` | **−94%~−95%** |
| Verify | `SLH_VERIFY_WOTS_SHARD` | −84% |

全文表：`qa/2026-10/2026-10-20-stable-SHAKE-多核单用例-全矩阵-NPU.md`

## ★ 下一刀

1. s 族（128s/192s/256s）Sign→KeyGen→Verify V2 NPU lean  
2. 写回 `qa/pqc_operators_perf.md` 延迟列  
3. SHA2 同协议后置

## ★ 机时纪律

首句「要用 / 不用了」。测完禁 keepalive。
