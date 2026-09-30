# AGENT_HANDOFF

**日期**：2026-09-30  
**分支**：`cursor/mldsa-keygen-pk-gm-flush-5806` tip=`ee999075`（待合 main · PR #26）  
**机时**：**不用了**（Sign/Verify N=40 lean 已采齐 · 无 keepalive）

---

## ★ 当前真相

### ML-DSA-87 aiv-ntt stable（交付展示）

路径：`examples/stable/ml-dsa/ml-dsa-87/aiv-ntt/stable-fips204-mldsa-{keygen,sign,verify}-aiv-ntt-87/`

| 算子 | mi=1 正确性 | mi=40 正确性 | ΣTD µs (1/40) | ops/s (1/40) |
|------|:-----------:|:------------:|--------------:|-------------:|
| KeyGen | PASS | PASS | **2138.7 / 2151.9** | **468 / 18588** |
| Sign | PASS | PASS | **3124.7 / 3134.8** | **320 / 12760** |
| Verify | PASS | PASS | **2417.2 / 2427.2** | **414 / 16480** |

- KeyGen 多 AIV 根因：标量 `__gm__ uint8` 写 pk 丢 32B；修复 tip `902e3908`（`pkLocal` + `CopyWordsToGm`）。
- 性能表：[`qa/active_metrics_summary.md`](qa/active_metrics_summary.md) **B3a**（incubating 同行已填）。
- lean：KeyGen `dsa87_keygen_lean_20260930T080123Z`；Sign/Verify `dsa87_sv_lean_20260930T082745Z`。

### 纪律

- 问「还要不要用机」→ **首句**只答「要用 / 不用了」（见 `AGENTS.md` · Cursor Cloud specific instructions）。

---

## ★ 下一刀

- 合 PR #26 → `main`（用户拍板）。
- Sign/Verify 战役 CT/图谱按既有队首；本刀 MULTI_INST NPU 已收口。
- **禁止**无交付缺口时挂 keepalive。
