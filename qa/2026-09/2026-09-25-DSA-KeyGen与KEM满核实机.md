# 2026-09-25 · ML-DSA-87 KeyGen + ML-KEM-1024 满核实机（910B3）

**机**：GitCode CANNLab · Ascend910B3 · `ASCEND_DEVICE_ID=0`  
**tip**：`64aa09f1` / 结果落盘后 handoff `9a73ec54`  
**口径**：正确性 = `run.sh -r npu` PASS；性能 = lean `msprof --application` → Σ **Task Duration**（µs），**禁止** host wall 冒充  
**纪律**：禁 CANNLab `git pull`（bundle sync）；测序 ①DSA→②KEM满核；**测完未挂 keepalive**；用户随后关机

---

## 1. ML-DSA-87 KeyGen（先测）

**用例**：`ascendc-tests/probe-f204-aiv-ntt-keygen-device`  
**脚本**：`scripts/cannlab/dsa87_keygen_ub_gm_ab.sh`

| KEYGEN_MEM | 正确性（pk/sk vs ACVP） | Σ Task Duration |
|------------|-------------------------|-----------------|
| ub | **PASS** | **2926.600 µs** |
| gm | **PASS** | **2287.200 µs** |

- 正确性轮：`/mnt/workspace/dsa87_keygen_ub_gm_ab_20260925T111449Z`（ub/gm PASS；首轮 lean 误用 `msprof_run.sh` CLI → ΣTD=NA，已修）
- 性能轮：`/mnt/workspace/dsa87_keygen_ub_gm_ab_20260925T112340Z`（`SKIP_CORRECTNESS=1` + 真 `msprof --application`）
- 本地副本：`/opt/cursor/artifacts/dsa87_keygen_results.tsv`

**解读**：本轮实测 **GM ΣTD < UB**（2287 < 2927），与「GM spill 应更慢」的工程预判不一致；以表为准，后续再查搬运/路径是否未打到预期瓶颈。

---

## 2. ML-KEM-1024 满核算子（后测）

**契约**：每 AI Core / AIV **1 完整算子实例**（`blockDim=N` + stride），**禁止**串行×N 假装吞吐。  
**探针**：
- aiv：`probe-f203-aiv-multi-inst-kem-keygen`（N≤40）
- cube：`probe-f203-cube-multi-inst-kem-keygen`（N≤20）

**脚本**：`scripts/cannlab/kem1024_fullchip_multi_inst_taskdur.sh`

| route | N | 正确性 | ΣTD µs | η vs N=1 | ops/s |
|-------|---|--------|--------|----------|-------|
| aiv | 1 | PASS | 840.720 | 1.0000 | 1189.5 |
| aiv | 2 | PASS | 842.520 | 0.9979 | 2373.8 |
| aiv | **40** | PASS | 852.400 | 0.9863 | **46926.3** |
| cube | 1 | PASS | 675.640 | 1.0000 | 1480.1 |
| cube | 2 | PASS | 679.600 | 0.9942 | 2942.9 |
| cube | **20** | PASS | 706.840 | 0.9559 | **28294.9** |

- 正确性轮：`/mnt/workspace/kem1024_fullchip_20260925T111554Z`（6/6 PASS；首轮 ΣTD=NA，同 msprof CLI 坑）
- 性能轮：`/mnt/workspace/kem1024_fullchip_20260925T113511Z`
- 本地副本：`/opt/cursor/artifacts/kem1024_fullchip_results.tsv`

**解读**：ΣTD 随 N 近似平坦（aiv η≈0.99 @40；cube η≈0.96 @20），ops/s ≈ N/ΣTD 近似线性 → **满核并行实例模型成立**，不是串行×N。

**cube MIX 坑（已修，SIM 门禁）**：AIV `GetBlockIdx()` 是全局 AIV 号，须 `/2` 得 AIC；否则 `SyncAll` 死锁。

### 2.1 严重缺口（用户不满意 · 记过）

**ML-KEM-512 / ML-KEM-768 满核本次未测。**  
原因（过程失职，不是技术不可行）：T23 首刀与一键脚本被窄化为 **只绑 1024**；开机窗口只跑了 `kem1024_fullchip_*`，没有把 512/768 放进同批矩阵。  
512/768 现有仅 **单实例** Ops12 ΣTD（2026-09-18），**不能**冒充满核。  
**下次开机强制**：`PARAMS=512,768,1024` 同批测完再关机；禁止再只交 1024 表。

---

## 3. 运维结论

| 项 | 结论 |
|----|------|
| 同步 | 只用 `sync_repo_via_bundle.sh`；apply 须 `checkout -f` + clean（远端脏树） |
| bundle | 正端用 `HEAD` ref，裸 SHA..SHA 会 empty bundle |
| lean | **禁止** `bash msprof_run.sh -o …`（无 CLI）；`msprof --application` + `--export=on` |
| 测序 | ① DSA KeyGen 正确性+性能 → ② KEM 满核时间/吞吐 |
| 卡时 | 测完 **禁** `agent_link_keepalive`；本轮 `NO_KEEPALIVE` |

一键：`bash scripts/cannlab/sync_then_run_from_agent.sh`（默认 `dsa-then-kem`）。

---

## 4. 合入

用户令：实验结果记档，并将本轮分支工作 **合入 main**（勿再擅自开分支）。
