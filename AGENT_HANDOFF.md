# AGENT_HANDOFF

**日期**：2026-09-17  
**分支**：`cursor/kem-2launch-sticky-1534`（本地 ahead；**未推送**）

---

## ★ 定位

**stable Ops12 晋级：有条件完成至 SIM**。  
`examples/stable/ml-kem/ml-kem-1024/{cube-ntt,aiv-ntt}/stable-*` ×12；NPU 待授权；**不推送**除非用户说推送。

---

## ★ 已完成（2026-09-17）

| 项 | 证据 |
|----|------|
| incubating NPU×10 | 12/12 PASS hang=0 → `qa/active_metrics_summary.md` **B2** |
| customspec + 复制晋级 | 12× `stable-*`；仅 `library/shared` + CANN/`scripts/` |
| **SIM Part A** | **12/12 PASS** vs liboqs；ticks 见 metrics **A2c** |
| **SIM Part B** | **cube PASS · aiv PASS**（KeyGen→Encaps→Decaps accept/reject） |
| roundtrip 接线 | `KEM_KG_EXT_SEED`/`EK_KEM_SRC`/`M_FILE`/`C_SRC` + wipe 保种 |

本地提交（未 push）：`2726f37` docs · `ccf7363` feat stable · `973957c` roundtrip hooks。

---

## ★ 下一刀（需用户授权）

1. stable NPU×N / lean msprof  
2. `git push` / 合入  
3. 可选：改 `stable_kem_liboqs_roundtrip.sh` 默认 DIR 指向新 cube-ntt stable

---

## ★ 入口

| 路线 | INDEX |
|------|-------|
| cube-ntt | [`examples/stable/ml-kem/ml-kem-1024/cube-ntt/INDEX.md`](examples/stable/ml-kem/ml-kem-1024/cube-ntt/INDEX.md) |
| aiv-ntt | [`examples/stable/ml-kem/ml-kem-1024/aiv-ntt/INDEX.md`](examples/stable/ml-kem/ml-kem-1024/aiv-ntt/INDEX.md) |
| 纪要 | [`qa/2026-09/2026-09-17-incubating-ops12-npu10-stable晋级.md`](qa/2026-09/2026-09-17-incubating-ops12-npu10-stable晋级.md) |
| SIM 产物 | [`qa/artifacts/stable-ops12-sim-20260917/`](qa/artifacts/stable-ops12-sim-20260917/) |
