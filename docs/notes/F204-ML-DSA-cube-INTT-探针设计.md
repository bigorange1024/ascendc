# F204 · C-DSA-CUBE-INTT（仿 NTT · 换 LUT）

**状态**：W1 **CPU+SIM PASS**（2026-10-02）· `tests_ok=true`（Γ candidate · retrospective）  
**所属 CT**：`T-MLDSA-CUBE-KEYGEN-WAVE`  
**用户钉死（2026-10-03）**：**INTT 仿 NTT 写；只换 LUT；计算过程不用换。**

---

## 0. 设计铁律

| 项 | 取值 |
|----|------|
| 核流水线 | **与 fwd 相同**：`ProcessDsaTilePipeline`（Split → AIC Mmad → Merge） |
| 差异面 | **仅 Host/装载的 BAT 表**：`M_mldsa_forward` → **`M_mldsa_inverse`** |
| 禁止 | 另写一套 butterfly/INTT 核；生产路径链 aiv-ntt |
| 探针 | `ascendc-tests/probe-f204-cube-intt-author/` |

与 KEM cube 壳同构：方向由 Host 选 LUT（KEM 的 `M4_ntt` / `M4_intt`）；DSA 这边是 phase BAT dense pack。

---

## 1. 已验证假说

`ProcessDsaTilePipeline` + **`M_mldsa_inverse`** ≡ ML-DSA inverse NTT（模 `q=8380417`）。

| 模式 | 结果 |
|------|------|
| CPU · batch=1 | PASS（256 系数模 q） |
| SIM · 910B4 · batch=1 | PASS · Total tick **32225** |

证据：`STATUS.md`；`/opt/cursor/artifacts/dsa_cube_keygen_wave/cube_intt_{cpu,sim}_b1.log`。

**曾踩坑（E0b）**：旧 `PQC_OPERATION=intt` 走 28B 非 `NttTilingData` → 看起来像「缺 INTT 核」。正解不是改核，而是 **intt 也走与 ntt 相同的 46×i32 tiling + 装 inverse BAT**。

---

## 2. KeyGen / 业务侧用法

设备侧调用语义仍是批：

- 正向：装 **forward** LUT → 同一 API  
- 逆向：装 **inverse** LUT → **同一 API**（可加 PreReduce32 前后处理，属 AIV 包装，不是换流水线）

小批（ℓ/k &lt; 16）用例内 pad，不跨例拼。

---

## 3. 契约与 I/O

- 输入：NTT 域 `int32` poly 批  
- 输出：系数域 `int32`（golden：`mldsa_inverse_ntt`；与 KeyGen 出口 `[0,q)` 对齐）  
- Host：`NttTilingData` + `M_phase{1,2}=inverse` + 同 `main` 启动器  

禁：`#include` aiv-ntt / 运行时 `thirdparty/`。

---

## 4. 战役位置

队首原语已绿 → CT `minimal_fill_head=C-DSA44-KEYGEN-CUBE`；`examples/` 仍 `permit=DENIED`。  
业务核里 NTT/INTT：**一套引擎 + 两张表**，勿再开「INTT 专用计算核」命题。
