# AGENT_HANDOFF

**日期**：2026-10-20  
**分支**：`main`  
**机时**：**不用了**

## ★ 本轮结论

1. FIPS 205 stable **两哈希族 × 六参数 × 三算子 = 36 格** V2 多核单用例已在 **`examples/stable/slh-dsa/{shake,sha2}/…`** 同树 dual-flag 落地（默认 V1；`SLH_*_SHARD=1` → V2；非另立算子包）。NPU ΣTD 矩阵已齐。
2. **liboqs 单线程 C ref 粗对比已记档**：相对 x86 ref，NPU 单核 ON 慢约 5×–16×；V2 优势主要在 KeyGen；Sign/Verify 多数 param 上 CPU 持平或更快。见 [`qa/2026-10/2026-10-20-liboqs单线程ref-vs-NPU-V2.md`](qa/2026-10/2026-10-20-liboqs单线程ref-vs-NPU-V2.md)。主表 §7/§8 已加 **表 C 指针**。

| 族 | Sign N35 Δ vs ON | KeyGen | Verify |
|----|------------------|--------|--------|
| SHAKE | −62%~−86% | **−94%~−95%** | −78%~−84% |
| SHA2 | −61%~−87% | **−93%~−94%** | −72%~−81% |

- SHAKE：`qa/2026-10/2026-10-20-stable-SHAKE-多核单用例-全矩阵-NPU.md`
- SHA2：`qa/2026-10/2026-10-20-stable-SHA2-多核单用例-全矩阵-NPU.md`

## ★ 下一刀

1. 可选：把表 C 数字从指针扩成 `pqc_operators_perf.md` 内嵌全表  
2. 可选：V1 吞吐与 V2 延迟对照讲义  

## ★ 机时纪律

首句「要用 / 不用了」。测完禁 keepalive。
