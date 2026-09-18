# AGENT_HANDOFF

**日期**：2026-09-18  
**分支**：`cursor/kem-2launch-sticky-1534`（已 push）

---

## ★ 定位

**stable Ops12（1024）SIM + NPU 正确性/RT 已绿**。  
**incubating Ops12 512/768**：Part A SIM **24/24** + Part B KEM RT **4/4（CPU+SIM）** 已绿。  
**下一刀**：**NPU**（开卡）正确性/RT；stable 晋级须用户明示。吞吐见 **T-npu-throughput**。

---

## ★ 已完成（2026-09-17 · 1024）

| 项 | 证据 |
|----|------|
| incubating/stable NPU×10 | 12/12 PASS；Σ Task Duration |
| KEM RT NPU | cube/aiv PASS |
| 产物 | `qa/artifacts/stable-ops12-npu10-20260917/` · `…-kem-rt-20260917T082030Z/` |

---

## ★ 下一刀：512 + 768 一口气方案（草案）

### 现状约束

- `examples/incubating/ml-kem/ml-kem-{512,768}/` **已整包冻结**（2026-09-16）：旧 Encaps/Decaps 有 NPU 卡死风险；落点 `examples/frozen/frozen-exp-mlkem-{512,768}-incubating/`。
- W4+glue / liboqs RT **历史上 CPU+SIM 曾绿**；**无** Ops12 式 `cube-ntt`/`aiv-ntt` 双路线；**禁**直接解冻当上机默认。
- 探针仍在 `ascendc-tests/history/ml-kem/ml-kem-{512,768}/`（可读参数/尺寸，勿当交付源抄码）。

### 推荐做法（对齐 1024 Ops12 成功路径）

**不要**把 frozen 旧树原样搬回 incubating。  
**应以已绿的 1024 Ops12（cube/aiv）为模板，按参数组派生 512（k=2）/768（k=3）**，再走与 1024 同构的验收漏斗。

| 阶段 | 做什么 | 门禁 |
|------|--------|------|
| **0. 规格** | 每参数组写/改 customspec（尺寸、η、du/dv、I/O 字节）；INDEX 骨架 `examples/incubating/ml-kem/ml-kem-{512,768}/{cube-ntt,aiv-ntt}/` | PDF/规格先于大改码 |
| **1. 派生实现** | 从 1024 Ops12 复制→改 `k`/CBD/编码长度/tiling；优先 **一条路线先通**（建议先 **aiv-ntt** 或先 **cube** 二选一，另一条镜像） | 自包含：`library/shared` + CANN/`scripts/` |
| **2. Cloud SIM** | Part A：6 算子×路线 CPU + `SIM_DIRECT=1` vs liboqs；Part B：KEM RT（`MLKEM_PARAM=512\|768` + `exp_kem*_liboqs_roundtrip.sh` / `stable_kem_liboqs_roundtrip.sh`） | max=0；accept+reject |
| **3. NPU**（需开卡） | 正确性×N + lean msprof Σus；KEM RT NPU；可选登记反推 ops/s（正式吞吐仍见 T-npu-throughput） | hang=0；与 1024 同驱动改参 |
| **4. 晋级** | `#交付#` → `examples/stable/ml-kem/ml-kem-{512,768}/…`；刷 baseline-registry / metrics | 用户明示交付语义 |

### 测试矩阵（一口气要绿的最小集）

每参数组（512 与 768 各跑一遍）：

1. **单算子**：kg/enc/dec/kk/ep/dp ×（选定路线；双路线则 ×2）· CPU + SIM  
2. **KEM RT**：liboqs 随机 → kg→ep→dp accept→reject · CPU + SIM（后 NPU）  
3. **NPU**：编一次 + SKIP_BUILD×N + 1× lean；RT×1  
4. **登记**：`qa/active_metrics_summary.md` + `qa/artifacts/…` stamp 目录  

### 风险与禁令

- **禁**默认上机 frozen 旧 Encaps/Decaps。  
- 卡死闸门：1024 Ops12 已证明新路径可过 NPU；512/768 须走同构 launch/同步模型，勿混入旧 `l18` 路径。  
- `ln -sfn` 绝对路径脏树（T2-npu-link）顺带改相对链。  
- 吞吐：先 Σus；加压 QPS 另开 T-npu-throughput。

### 建议执行顺序（并行度）

1. Cloud：规格 + 512 **一条路线** 6 算子 SIM → RT  
2. Cloud：768 同构镜像  
3. 第二条：第二条路线（cube↔aiv）  
4. 有卡：NPU 矩阵 512∥768（或串行省卡时）  
5. `#交付#` stable  

### 2026-09-18 进度快照（derive）

- **Part A SIM**：`qa/artifacts/ops12-derive-512-768/sim/results.tsv` → **24/24 PASS**。
- **Part B KEM RT**：`qa/artifacts/ops12-derive-512-768/rt/results.tsv` → **4/4 PASS**（512/768 × aiv/cube · CPU+SIM_DIRECT；accept+reject）。
- **RT hooks**：12 树 `gen_data.py`/`run.sh` 已接 `KEM_KG_EXT_SEED` / `EK_KEM_SRC`+`M_FILE` / `DK_KEM_SRC`+`C_SRC`/`KEM_DECAPS_REJECT`（`rt-hooks.md`）。
- **未做**：NPU RT；`#交付#` → stable。

---

## ★ 入口

| 项 | 路径 |
|----|------|
| 1024 Ops12 | `examples/stable/ml-kem/ml-kem-1024/{cube-ntt,aiv-ntt}/` |
| 512/768 incubating Ops12 | `examples/incubating/ml-kem/ml-kem-{512,768}/{cube-ntt,aiv-ntt}/` |
| 512/768 冻结源（只读） | `examples/frozen/frozen-exp-mlkem-{512,768}-incubating/` |
| Part A/B 产物 | `qa/artifacts/ops12-derive-512-768/{sim,rt}/` |
| RT 脚本 | `scripts/stable_kem_liboqs_roundtrip.sh`（`MLKEM_PARAM=512\|768` + KEYGEN/ENCAPS/DECAPS_DIR） |
| 纪要 | `qa/2026-09/2026-09-17-incubating-ops12-npu10-stable晋级.md` |
| TODO | **T-npu-512-768** / **T-npu-throughput** |
