# 2026-10-09 — 为何 device WOTS「批」比标量慢？

关键字：**根因** · OneShot vs ProcessInline · 基线修订 · 非假绿正确性

## 干净对照（同日独占 SIM · Ascend910B4）

| 路径 | SHAKE 引擎 | Total tick | vs 标量 |
|------|------------|-----------:|--------:|
| **A device 标量** `WOTS_PK=OFF` | `Shake256OneShotSafe`（栈上 keccak） | **2995101** | 1× |
| **C hash-batch** `wots_leaf0` | `ProcessInline`×16(F)+1(T) | **3322517** | **1.109×（+10.9%）** |
| **B device 批** F+T 均 ProcessInline | 同上 + device 胶水 | **3695537** | **1.234×（+23.4%）** |
| 昨 E5c device 批（T=OneShot） | ProcessInline×16 + OneShot T | 3477036 | 1.161× |
| 历史标量（2026-10-06） | OneShot | 3365080 | （旧基线，偏高） |

日志：`inv-wots-scalar-device-sim.log` · `inv-wots-batch-device-sim.log` · `inv-wots-hash-batch-sim.log`

## 根因（按证据强度）

### 1. 主因：ProcessInline 单条比 OneShot 重（SIM）

`KernelShakeGeneral::ProcessInline` → 仍对 batch 内消息 **串行 `ProcessOne`**，吸收/挤出走 `LocalTensor` `GetValue`/`SetValue`。  
`Shake256OneShotSafe` 直接在 `uint64_t a[25]` 上 `KeccakF1600Kernel::PermuteChain`，SIM 更轻。

因此：

- **E1 Bridge「1.77×」** 成立，但是 **ProcessInline(batch=N) vs N×ProcessInline(batch=1)**，同族摊销。
- **不能**外推为「ProcessInline 批一定快过 OneShot」。
- WOTS leaf0 上：同日干净测，**OneShot 标量最快**；ProcessInline 批反而慢约 11–23%。

### 2. 次因：device 胶水税

同为 ProcessInline 时，device 批 **3695537** vs hash-batch **3322517**（约 **+11%**）：

- `WotsPkBatchScratch` / TPipe 与 GM 进出
- ADRS 经 `Ctx` 反复 `AdrsSet*`
- `chainUb → tmp[560]` 额外拷贝

### 3. T 也改 ProcessInline 更差

device：T=OneShot **3477036** → T=ProcessInline **3695537**（再慢一截）。  
说明 batch=1 的 ProcessInline T **不如** OneShot T。

### 4. 历史 E2「+1.3%」需修订口径

E2 用历史标量 **3365080** vs hash-batch **3322365**。  
同日标量重测为 **2995101**（更低）。按新基线，hash-batch **并不更快**。  
正确性结论不变；**性能叙述应改为：批砖相对「多次 ProcessInline」有摊销，相对精简 OneShot 在 WOTS leaf0 SIM 上未赢。**

## FORS E4「+16%」仍有效吗？

E4 对照是 **ProcessInline batch vs ProcessInline serial**（同引擎），摊销结论仍成立。  
**尚未**做 FORS OneShot 对照；若改 OneShot，端到端谁快待测。

## 工程含义

1. device 默认宜 **关闭** `SLH_WOTS_PK_BATCH`（SIM 性能），代码保留作正确性/未来 NPU 对照。  
2. 真加速方向：让批路径在 **单条哈希成本 ≤ OneShot**（减 UB 标量访问 / 真向量吸收），或 NPU ΣTD 重测（SIM 税≠真机）。  
3. Sign 全量 SIM 前，勿假设「已挂批 = 已加速」。

## 正确性

三路径 wots pk 均 vs liboqs/Python **PASS**；变慢是性能问题，不是算错。
