# AGENT_HANDOFF

**日期**：2026-09-17  
**分支**：`cursor/kem-2launch-sticky-1534`（本地 ahead；**未推送**）

---

## ★ 定位

**stable 晋级进行中**：incubating Ops12（cube-ntt + aiv-ntt，12 PKE/KEM）→ `examples/stable/ml-kem/ml-kem-1024/{cube-ntt,aiv-ntt}/stable-*`。  
本轮门禁：**SIM only**（Part A 单算子 vs liboqs；Part B KEM roundtrip）；**不上 NPU**；**不推送**除非用户说推送。

---

## ★ 已完成（2026-09-17）

| 项 | 证据 |
|----|------|
| incubating NPU×10 | **12/12 PASS** hang=0；Σ Task Duration 已写入 `qa/active_metrics_summary.md` **B2** |
| baseline-registry | 六份 `docs/specs/fips203-mlkem1024-*-baseline-registry.md` 注现行 dual-route `stable-*` |
| customspec | 12× `stable-*-实现方案-customspec.{tex,pdf}` |
| 复制晋级 | 12× 自包含目录；仅 `library/shared` + CANN/`scripts/`；中文交付文件头 |
| INDEX | `examples/stable/**`、`examples/INDEX.md`、`qa/` 当日纪要 |
| Smoke SIM | cube Encrypt：**PASS** tick **1004762** · liboqs max=0 · host_launch=1 |

本地提交：`2726f37` docs registry · `ccf7363` feat stable 12 ops（**未 push**）。

---

## ★ P0 进行中

1. **Part A**：12× `SIM_DIRECT=1 bash run.sh -r sim` 顺序跑（禁并行）→ `/opt/cursor/artifacts/stable-ops12-sim-20260917/`
2. **Part B**：双路线 `stable_kem_liboqs_roundtrip.sh`（SKIP_CPU=1，SIM_TRIALS=1）
3. 回填各 `STATUS.md` + `active_metrics_summary` A2c；刷新本 HANDOFF

---

## ★ 目录入口

| 路线 | INDEX |
|------|-------|
| cube-ntt stable | [`examples/stable/ml-kem/ml-kem-1024/cube-ntt/INDEX.md`](examples/stable/ml-kem/ml-kem-1024/cube-ntt/INDEX.md) |
| aiv-ntt stable | [`examples/stable/ml-kem/ml-kem-1024/aiv-ntt/INDEX.md`](examples/stable/ml-kem/ml-kem-1024/aiv-ntt/INDEX.md) |
| 预研源 | [`examples/incubating/ml-kem/ml-kem-1024/`](examples/incubating/ml-kem/ml-kem-1024/) |
| 纪要 | [`qa/2026-09/2026-09-17-incubating-ops12-npu10-stable晋级.md`](qa/2026-09/2026-09-17-incubating-ops12-npu10-stable晋级.md) |

---

## ★ 不做（除非用户另授权）

- NPU 上机 / lean msprof（stable）
- `git push` / 开 PR
- 从 `frozen/` 抄码
