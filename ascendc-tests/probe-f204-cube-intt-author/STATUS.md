# STATUS — probe-f204-cube-intt-author

| 项 | 值 |
|----|-----|
| 能力 | **`C-DSA-CUBE-INTT`**（candidate · W1 · `tests_ok`） |
| 设计 | **仿 NTT；只换 LUT（`M_mldsa_inverse`）；计算过程不换** |
| 来源 | 自 `probe-f204-cube-ntt-author` 派生；同 `ProcessDsaTilePipeline` |
| CPU | **PASS** · batch=1 · 模 q（2026-10-02） |
| SIM | **PASS** · Total tick **32225**（Ascend910B4 · SIM_DIRECT · batch=1） |
| 禁依赖 | aiv-ntt / `C-DSA-AIV-INTT` 实现（仅对照） |

对照：aiv Gather-INTT SIM tick ≈16129（单 AIV；不可比直接当依赖）。

更新：2026-10-03（用户钉死「换 LUT」）
