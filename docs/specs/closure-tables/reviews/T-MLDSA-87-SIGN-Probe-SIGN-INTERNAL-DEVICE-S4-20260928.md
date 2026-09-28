# T-MLDSA-87-SIGN · Probe · C-DSA87-SIGN-INTERNAL Device S4 aiv-ntt（正向）· 2026-09-28

## Verdict: PASS（有条件 · minor）

**§5.1** P1–P6：正向 Gather 嵌合 + ACVP 正确性齐；INTT/点积未换为 aiv（author 无 INTT）记 **minor**。  
CPU + SIM（tick=7446383）齐。  
**recommended_next**：`C-DSA87-SIGN-INTERNAL`（S4 续：INTT/点积向量化，或认缺口进 Certify-prep）

## Findings

| # | 条 | 结果 |
|---|-----|------|
| P1 | `bash run.sh` CPU+SIM exit 0；STATUS PASS | PASS |
| P2 | graph.yaml evidence 刷新 S4 tick | PASS（本刀回写） |
| P3 | CT `minimal_fill_head` 仍 `C-DSA87-SIGN-INTERNAL`；review_path 本文件 | PASS |
| P4 | INDEX / PENDING_CERT / reviews 登记 | PASS（本刀） |
| P5 | 未改 examples/；未 Alg.2 上核；permit=DENIED | PASS |
| P6 | recommended_next 见上（S4 未全清 INTT → 同 id 续或 S5 话术待人决） | PASS |

## Required fixes

无 blocker。可选下一刀：新建 Gather INTT（author 无现成）或接受标量 INTT 进 Certify-prep。

## recommended_next

capability: `C-DSA87-SIGN-INTERNAL`（S4 续 / 或用户拍板 Certify-prep）  
rationale: 正向 aiv-ntt 已嵌且 ACVP 绿；INTT 不在 `C-DSA-AIV-NTT` 资产内。

## Notes

- Approach A：`SIGN_NTT=aiv|scalar` 同探针  
- tick 相对 S3 −3.5%；墙钟未降（SIM）
