# AGENT_HANDOFF

**日期**：2026-09-30  
**分支**：`main`

---

## ★ 当前

- incubating ML-DSA-87 aiv-ntt KeyGen/Sign/Verify：CPU+SIM 绿 · `MULTI_INST` 就绪
- **下一刀**：baseline-registry → 复制晋级 `examples/stable/ml-dsa/…`；NPU 单核(`MULTI_INST=1`) + 满核(`MULTI_INST≤40`) 一并测

## ★ NPU 口径（用户钉）

| 档 | 命令 |
|----|------|
| 单核单用例 | `MULTI_INST=1 bash run.sh -r npu -v Ascend910B3` |
| 满核每核一例 | `MULTI_INST=40 bash run.sh -r npu -v Ascend910B3`（按卡 AIV 数改 N） |

禁改 AscendC 业务核；只改 env。
