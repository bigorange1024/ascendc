# AGENT_HANDOFF

**日期**：2026-10-19  
**分支**：`cursor/slh-sha2-stable-wave2`（PR #31）  
**机时**：**CANNLab 已关机**；下次上机重新 bootstrap，`which_npu.sh` 选机。

## ★ 当日完成 — FIPS 205 stable 合入 `BATCH_INST`（收尾）

| 项 | 状态 |
|----|------|
| 范围 | stable × HASH∈{shake,sha2} × 六参数 × KG/Sign/Ver = **36** |
| 来源 | incubating 已验收契约原样合入；默认 `BATCH_INST=1` |
| 脚本 | `TREE=stable`（默认）· `slhdsa_batch_*` |
| CPU 冒烟 | **11/11 PASS**（shake-128f 三算子×{1,8}；sha2-128f Sign/Ver×{1,8}；shake-192f Ver 1×2） |
| NPU | 关机未复测；下次 `TREE=stable bash scripts/hidevlab/slhdsa_batch_allparams_e2e_npu_chain.sh` |
| 日志 | [`qa/2026-10/2026-10-19-SLH-DSA-stable合入BATCH_INST.md`](qa/2026-10/2026-10-19-SLH-DSA-stable合入BATCH_INST.md) |

## ★ 下一主线 — FIPS 203 / 204 批处理

见 [`qa/2026-10/2026-10-19-FIPS203-204批处理下一步.md`](qa/2026-10/2026-10-19-FIPS203-204批处理下一步.md)。

要点：
- **204**：已有 `RUN_ITERS`（摊 launch）；独立槽 `BATCH_INST` 需用户拍板是否开探针。
- **203**：尚无核内多用例 → 优先 Decaps `RUN_ITERS` lean。
- **205**：非阻塞；仅上机时补 stable NPU 链。

## ★ 仍有效 — ML-DSA `RUN_ITERS`（2026-10-16）

stable AIV · 44/65/87 × 三算子 × N∈{8,40} × R∈{2,8,32} · **54/54 PASS**  
[`qa/2026-10/2026-10-16-ML-DSA-44-Verify-每核RUN_ITERS计划.md`](qa/2026-10/2026-10-16-ML-DSA-44-Verify-每核RUN_ITERS计划.md)

## ★ 仍有效基线 — SLH `BATCH_INST` 读数（2026-10-15）

incubating NPU **108/108 PASS** · 主表 §7/§8 表 B；stable 2026-10-19 同契约。

## ★ 机时纪律

CONNECT_OK → sync → **整链不停** → STATUS → commit。测完禁 keepalive。问机状态首句只能「要用 / 不用了」。
