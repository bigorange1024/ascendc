# 2026-09-29 · T23 KEM 多实例 Encaps / Decaps

## 决策

- 克隆 stable aiv-ntt Decaps → `ascendc-tests/probe-f203-aiv-multi-inst-kem-decaps{,-k2,-k3}`，套用 KeyGen T23 `MULTI_INST` 模式；**不**改 `examples/stable`。
- Device：`aiv_decaps(..., nInst)`；`bid=GetBlockIdx()`；`bid>=nInst` 早退；dk/c/K/workspace 按实例步进，LUT 共享。
- Host/gen/verify：打包 I/O；`MULTI_INST` 默认 2；参数尺寸 1024/512/768 各自锁定。

## 验证

- `MULTI_INST=2 bash run.sh -r cpu -v Ascend910B4` @ `probe-f203-aiv-multi-inst-kem-decaps`：**PASS**（inst0/1 K max=0 ≡ liboqs）。
- k2/k3：已脚手架；本轮未跑 CPU。
- SIM / NPU：**NPU 满核已测**（2026-09-29 · 见 [DSA-WireV2与KEM全算子满核NPU全量](2026-09-29-DSA-WireV2与KEM全算子满核NPU全量.md)）。

## 脚手架

- `scripts/scaffold_kem_aiv_multi_inst_decaps.py`

---

## T23 cube Encaps 多实例（本轮）

### 决策

- 克隆 stable cube-ntt Encaps → `probe-f203-cube-multi-inst-kem-encaps{,-k2,-k3}`；套用 KeyGen cube multi-inst：`MIX_AIC_1_2` · `aicIdx` · **SyncAll 前禁止 return**。
- per-instance：`c/a_hat/y/e1/e2/ek/K/rho/r/t_pub/m/ws_ntt/ws_intt/scratch`；共享：`gammas` + tiling 常量。
- Host：`MULTI_INST` 默认 2、max 20；`blockDim=nInst`；packed ek|m → c|K。
- 脚手架：`scripts/scaffold_kem_encaps_cube_multi_inst.py`（**不**改 `examples/stable`）。

### 验证

| 探针 | CPU `MULTI_INST=2` |
|------|---------------------|
| `probe-f203-cube-multi-inst-kem-encaps`（1024） | **PASS** · inst0/1 c/K max=0 · wall≈2.35s |
| `…-encaps-k2`（512） | **PASS** · max=0 · wall≈2.18s |
| `…-encaps-k3`（768） | **PASS** · max=0 · wall≈2.17s |

- SIM / NPU：**NPU 满核已测**（2026-09-29 · 见 [全量纪要](2026-09-29-DSA-WireV2与KEM全算子满核NPU全量.md)）。

---

## T23 cube Decaps 多实例（本轮）

### 决策

- 克隆 stable cube-ntt Decaps → `probe-f203-cube-multi-inst-kem-decaps{,-k2,-k3}`；**不**改 `examples/stable`。
- Device：`MIX_AIC_1_2` · `aicIdx=AIC?raw:raw/2` · `active=aicIdx<nInst`；stride per-instance；`gammas`/tiling 共享。
- **SyncAll（相对 KeyGen 加强）**：
  - `DecPhaseBody` 内含 **1× SyncAll**（prep 后）→ **全体核必须进入**；prep/CrossCore 用 `active` 门控。
  - `EncComputePhaseBody` 内含 **5× SyncAll**（NTT/matvec/INTT/pad/INTT）→ **全体进入**；工作 `if (active)`。
  - fused 入口另有 **3× SyncAll**（D→G、G→E、E→FO）无条件。
  - 禁在任一 SyncAll 前 `return`；inactive 跳过工作但仍同步。
- Host/gen/verify：packed `dk|c` → `K`；尺寸 1024:3168/1568；768:2400/1088；512:1632/768。
- 脚手架：`scripts/scaffold_kem_cube_multi_inst_decaps.py`。

### 验证

| 探针 | CPU `MULTI_INST=2` |
|------|---------------------|
| `probe-f203-cube-multi-inst-kem-decaps`（1024） | **PASS** · inst0/1 K max=0 · wall≈2.56s |
| `…-decaps-k2`（512） | **PASS** · max=0 · wall≈2.55s |
| `…-decaps-k3`（768） | **PASS** · max=0 · wall≈2.61s |

- SIM / NPU：**NPU 满核已测**（2026-09-29 · 见 [全量纪要](2026-09-29-DSA-WireV2与KEM全算子满核NPU全量.md)）。

### 验证（NPU 满核 · 个位 ops/s · N=20）

| 参数 | Encaps ops/s | Decaps ops/s |
|------|--------------|--------------|
| 512 | **62566** | **33306** |
| 768 | **44103** | **23876** |
| 1024 | **30647** | **17801** |
