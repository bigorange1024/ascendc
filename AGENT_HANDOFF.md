# AGENT_HANDOFF

**日期**：2026-09-17  
**分支**：`cursor/kem-2launch-sticky-1534`（本地 ahead；**未推送**）

---

## ★ 定位

**stable Ops12：SIM + NPU 正确性/RT 已绿**；性能主口径仍是 Σ Task Duration。  
吞吐实测见 TODO **T-npu-throughput**。**不推送**除非用户说推送。

---

## ★ 已完成（2026-09-17）

| 项 | 证据 |
|----|------|
| incubating NPU×10 | 12/12 PASS hang=0 → `qa/active_metrics_summary.md` **B2** |
| customspec + 复制晋级 | 12× `stable-*`；仅 `library/shared` + CANN/`scripts/` |
| **SIM Part A/B** | 12/12 + KEM RT cube/aiv PASS |
| **stable NPU×10** | 12/12 PASS；Σus → `qa/artifacts/stable-ops12-npu10-20260917/` |
| **stable KEM RT NPU** | cube/aiv PASS → `qa/artifacts/stable-ops12-kem-rt-20260917T082030Z/` |

---

## ★ 下一刀

1. **T-npu-throughput**：择机测吞吐（勿用 host_wall；可加压 / 多流 / `thr_ops_s=1e6/Σus` 入库）  
2. `git push` / 合入（需授权）  
3. 可选：更多 NPU trials / RT msprof

---

## ★ 入口

| 路线 | INDEX |
|------|-------|
| cube-ntt | [`examples/stable/ml-kem/ml-kem-1024/cube-ntt/INDEX.md`](examples/stable/ml-kem/ml-kem-1024/cube-ntt/INDEX.md) |
| aiv-ntt | [`examples/stable/ml-kem/ml-kem-1024/aiv-ntt/INDEX.md`](examples/stable/ml-kem/ml-kem-1024/aiv-ntt/INDEX.md) |
| 纪要 | [`qa/2026-09/2026-09-17-incubating-ops12-npu10-stable晋级.md`](qa/2026-09/2026-09-17-incubating-ops12-npu10-stable晋级.md) |
| SIM 产物 | [`qa/artifacts/stable-ops12-sim-20260917/`](qa/artifacts/stable-ops12-sim-20260917/) |
