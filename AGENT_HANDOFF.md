# AGENT_HANDOFF

**日期**：2026-09-28  
**分支**：当前工作分支（勿擅自开分支 / 勿 push）

---

## ★ 本轮交付：Gather-INTT 融合末乘

| 项 | 值 |
|----|-----|
| 探针 | `ascendc-tests/probe-f204-aiv-ntt-intt-gather/` |
| 能力 | `C-DSA-AIV-INTT`（`tests_ok: true`） |
| Step A | `prove_fuse_scale.py` PASS |
| CPU / SIM | PASS / PASS · tick **≈16123** |
| 末 N-pass | **核内不存在** |
| 笔记 | [`docs/notes/F204-ML-DSA-Gather-INTT-融合末乘实验.md`](docs/notes/F204-ML-DSA-Gather-INTT-融合末乘实验.md) |

**不**声称 Sign full S4 完成；Sign Device INTT 仍标量，原语可后续嵌。

---

## ★ 现行焦点：ML-DSA-87 Sign_internal（aiv-ntt）

| 项 | 路径 / 状态 |
|----|-------------|
| CT | `T-MLDSA-87-SIGN` · `DENIED` · Certify-prep |
| 正向 | S4 Gather aiv-ntt 已绿 |
| INTT 原语 | **本轮已绿**（尚未嵌 Sign） |
| 禁 | `examples/`；**勿 push**；不催升 Γ |

---

## ★ 旁路：KEM 满核上机（可同批）

见既有 `scripts/cannlab/kem_fullchip_all_params_taskdur.sh`。
