# F205 SLH-DSA-SHAKE · 向量化 / 批哈希：方法与缺项

**日期**：2026-10-08  
**命题**：在已有标量 AscendC SLH-DSA-SHAKE 实验探针与 `C-SHAKE-XOF`（UB batch）上，把 **彼此独立的 SHAKE 调用收成一批** 计算，先 **SIM** 证正确性与 tick 相对标量基线，再议 NPU。  
**现行 CT**：`T-SLHDSA-SHAKE-VEC`  
**战役 RG**：`docs/rg-slhdsa-shake-vec.yaml`

---

## 1. 挂靠已有 \(\Gamma\) / 候选（可复用 vs 须新开）

| 资产 | 判定 | 说明 |
|------|------|------|
| `C-SHAKE-XOF` | **复用（Γ）** | `Process` / `ProcessInline` 已支持 `batch` 条独立消息；**不等于** SLH 调度已证 |
| `C-KECCAK-F1600` | **复用（Γ）** | 置换原语；标量路径与 XOF 核共用 |
| `C-SLHDSA-SHAKE128-PARAM-CARD` | **复用（candidate）** | 先钉 128s/f；192/256 后置 |
| Host smoke（history） | **考古** | 不进本 T；golden 走 device `vendor_slh` / liboqs |
| 标量 device 探针 | **基线（新 candidate）** | `probe-f205-slhdsa-shake-device` 已 CPU/NPU 绿；SIM WOTS/Verify 有 tick |
| ML-DSA / ML-KEM 向量积木 | **不可硬套** | 格运算 ≠ 哈希树；只复用「独立作业 → batch」工程模式 |
| cannbot-skills | **本 T 要** | Device/SIM 刀：sync-audit；单 AIV 批哈希可简化，禁止假装已审计 |

---

## 2. 方法（收成一批的合法切面）

Sign/KeyGen 内 SHAKE 调用分两类：

| 切面 | 依赖 | 批处理 |
|------|------|--------|
| WOTS `len` 条 chain 的**同一步** / 多条 chain 的 PRF | chain 间独立 | **收一批**（batch≈35） |
| FORS `k` 棵树同层节点 | 树间独立 | **收一批**（128s k=14 · 128f k=33） |
| Merkle 同一层多个兄弟 | 同层独立 | **可批** |
| 单条 WOTS chain 深度（w−1 步） | 严格串行 | **禁止跨步批** |
| 树父节点依赖子哈希 | 层间串行 | **禁止跨层伪批** |

**工程桥**：ADRS+域分离拼包 → 行优先 `[batch, maxMsgLen]` → `KernelShakeGeneral::ProcessInline`（内嵌）或独立 launch `Process` → 按行拆回 n 字节摘要。  
**对照**：同输入下标量 `Shake256OneShotSafe` / liboqs golden 逐字节一致。

---

## 3. MinimalFill（SIM 优先）

| 序 | id | 为何 · 建议探针 |
|----|-----|-----------------|
| V0 | `C-SLHDSA-SHAKE-SCALAR-DEVICE` | 登记标量基线（已有证据） |
| V1 | `C-SLHDSA-HASH-INDEP-SCHED` | 独立哈希作业表 / 禁串行批（笔记+RG） |
| V2 | `C-SLHDSA-SHAKE-BATCH-BRIDGE` | **已绿** E1：`probe-f205-slhdsa-shake-hash-batch` CPU+SIM · batch 1/8/35 |
| V3 | `C-SLHDSA-WOTS-BATCH-SIM` | **已绿** E2/E3：tick 3322365 vs 标量 3365080（+1.3%） |
| V4 | `C-SLHDSA-FORS-BATCH-SIM` | **已绿** E4：叶子批 tick 430590 vs serial 512645（+16%） |
| V5 | `C-SLHDSA-SIGN-VEC-SIM` | **现行队首**：Sign 路径挂批调度 · SIM |

NPU lean ΣTD **不进本 T 队首**（机已关；SIM 绿后再开）。

---

## 4. Forbidden

- `X-NO-BATCH-SERIAL-HASH-CHAIN`：禁止把串行 chain/层间依赖打成假 batch。  
- 禁止 ML-DSA 常量/核冒充 SLH。  
- 禁止无 CT 写 `examples/`；`gamma_policy=retrospective`。  
- 禁止用 host wall_sec 当性能主口径（SIM 用 Total tick；真机用 ΣTD）。

---

## 5. 能力实验序列（先 SIM）

| 实验 | 目标 | 入口（拟） | 成功判据 |
|------|------|------------|----------|
| **E1** | Bridge：固定 `batch∈{1,8,35}` 短消息 SHAKE256→n | `probe-f205-slhdsa-shake-hash-batch` | **PASS**；同族摊销有，但 vs OneShot×35 **更慢**（245514 vs 236207） |
| **E2** | WOTS：`len` 路同一步 F/PRF 一批 | `SLH_PROBE=wots_leaf0` | **含于 E3** |
| **E3** | WOTS leaf0 全量批调度 | `probe-f205-slhdsa-shake-hash-batch` | **PASS** tick **3322365** vs 标量 3365080 |
| **E4** | FORS：k 路同层批 | `SLH_PROBE=fors_leaves` | **PASS** PI vs PI-serial +16%；vs OneShot **更慢**（430683 vs 361721） |
| **E5** | Sign 挂接（128f 优先，k 大） | `probe-f205-slhdsa-shake-device` | CPU+SIM accept vs liboqs；tick 对照 |

目录约定：砖块探针拟名 **`probe-f205-slhdsa-shake-hash-batch`**（不钉参数组）；全链路仍在 **`probe-f205-slhdsa-shake-device`**。

---

## 6. cannbot / 工程注意

- 内嵌路径必须 `ProcessInline`（勿在外层 blockIdx≠0 时用 `Process` 空转）。  
- `maxMsgLen` 8 对齐；SIM 上 UB DataCopy 后勿依赖错误标量读（既有 SHAKE 纪律）。  
- 单 AIV 标量/批砖块：sync-audit 可简化，但须在 CT cannbot 字段如实记录。
