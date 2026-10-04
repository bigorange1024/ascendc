# F204 · ML-DSA-44 KeyGen · cube-ntt 探针设计（W2）

**状态**：**齐**（2026-10-03 · CPU+SIM ACVP）  
**CT**：`T-MLDSA-CUBE-KEYGEN-WAVE` · 已填 `C-DSA44-KEYGEN-CUBE` · 下一队首 `C-DSA65-KEYGEN-CUBE`  
**permit**：`examples/` 仍 **DENIED**；本刀只写 `ascendc-tests/` + 文档。  
**禁**：aiv-ntt 引擎；双主人共享 Cube；擅自 commit/push。

---

## 1. 目标能力

`C-DSA44-KEYGEN-CUBE`：设备 `KeyGen_internal(ξ)→(pk,sk)`，route=**cube-ntt**，驻留 **1 MIX=1 用例**。

| 对拍 | 结果 |
|------|------|
| Host/golden | ACVP tc0 `seed.bin` + pk/sk |
| CPU | **PASS** |
| SIM | **PASS** · Total tick **1929816** |
| 自包含 | 禁 `#include` aiv-ntt；Cube 核/LUT vendored |

---

## 2. 实现铁律（接 W1）

| NTT | INTT |
|-----|------|
| `CubeNtt::Process` + **forward** LUT | **同一流水线** + **inverse** LUT |
| 用例内批：ℓ=4（pad→16） | 用例内批：k=4（pad→16） |

采样 / Â◦ŝ1 点乘 / Power2Round / pack：AIV0@logical-block0。  
`blockDim=16`（`UseParallelDirectBat` / BAT tile；≠ KEM 壳默认 `blockDim=1`，但仍 **1 Host launch ≈ 1 用例**）。

---

## 3. 设备相位（已实现 `kg_fused_1`）

```text
AIV0@b0: H(ξ)→(ρ,ρ',K)；ExpandS → s1,s2
ALL:  SyncAll
AIV0@b0: pad s1→cube_x + DCCI
ALL:  SyncAll → CubeNttBatch(fwd) → SyncAll
AIV0@b0: DCCI(z)→ŝ1；SampleNTT 行 + Σ Â◦ŝ1 → acc
ALL:  SyncAll
AIV0@b0: pad acc→cube_x + DCCI
ALL:  SyncAll → CubeNttBatch(inv) → SyncAll
AIV0@b0: DCCI(z)→t；Power2Round；pk/sk pack
```

`KERNEL_TYPE_MIX_AIC_1_2`；dual user workspace（fwd/inv）避免设备 memset。

**SIM 教训**：标量 GM `CopyPolysPad16/Out` 与 Cube `DataCopy` 之间必须 `DataCacheCleanAndInvalid`（整 DCache / CACHELINE_OUT）；缺则 CPU 绿、SIM t1 错。

---

## 4. 探针路径

`ascendc-tests/probe-f204-cube-keygen-device-44/`

- 入口：`vendor/cube_ntt/ntt.cpp` → `kg_fused_1`（原 standalone `ntt` 入口已替换）
- 业务：`include/dsa_gm_stages.hpp`（Sample / MatvecReduce / Pack）
- Fixtures：`scripts/gen_data.py` ACVP tc0 + `gen_cube_luts.py`

---

## 5. 先导实验 E5（已做）

cube 探针 **B=4**（=44 的 ℓ/k）fwd/INTT：CPU+SIM **PASS** — `/opt/cursor/artifacts/dsa_cube_keygen_wave/E5_SUMMARY.md`。

## 6. 探针实现状态

| 模式 | 结果 |
|------|------|
| CPU 1-launch | **PASS** ACVP pk/sk |
| SIM 1-launch + DCCI | **PASS** tick 1929816 |
| （历史）SIM multi-launch | FAIL 507000 / 零输出 — 已弃 |

`C-DSA44-KEYGEN-CUBE`：**tests_ok=true**。下一刀 65。
