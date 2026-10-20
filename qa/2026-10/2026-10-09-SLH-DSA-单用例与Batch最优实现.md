# 2026-10-09 — 单核下的单用例 / Batch 最优实现

关键字：**单核=1 AIV** · **关心点=Batch** · 最优仍是 N×OneShot · ProcessInline 批更慢 · 多核后置

> **范围**：只谈 **单 AIV**（`blockDim=1`）。多核 `Process()` 仅附录一笔，非本笔记主线。

## 一句话

| 场景 | 单核最优实现 | AIV | Bridge×35 tick |
|------|--------------|----:|---------------:|
| **单用例** | `Shake256OneShotSafe` + `PermuteFast` | **1** | （单条） |
| **Batch** | **同一套 OneShot，对 N 条独立消息串行循环**（无中间拷贝） | **1** | **202421** |

**Batch 不要默认走 `ProcessInline` 批**：同为 1 AIV 时，PI batch=35 = **245375**（比 OneShot 慢 **+21.2%**）。

---

## 1. 单核单用例

- **实现**：device / 探针栈上 `Shake256OneShotSafe`（或 `SlhOneShot::Shake256`），置换 **`PermuteFast`**。  
- **用核**：**1 AIV**（入口 `GetBlockIdx()!=0` 早退；host `blockDim=1`）。  
- **证据**：device WOTS 标量 **~2.995M** tick（干净对照）。  
- **代码锚点**：`probe-f205-slhdsa-shake-device/include/slh_shake_keygen.hpp` 内 `Shake256OneShotSafe`。

单条时不需要任何「批」API；`ProcessInline(batch=1)` 反而更重（UB `GetValue`/`SetValue` 吸收路径）。

---

## 2. 单核 Batch（主关心）

### 2.1 推荐实现（交付默认）

**形态**：在 **同一颗 AIV** 上，对 `b = 0..N-1` 循环调用 OneShot；每条消息指针直接指向数据，**不要**先拷进 `[batch, maxMsgLen]` 行缓冲再喂 `KernelShakeGeneral`。

```text
for b in 0..N-1:
    Shake256(out[b], msg[b], len[b])   // 栈上 state + PermuteFast
```

- **探针**：`SLH_PROBE=bridge_oneshot` + `SLH_BATCH=35`  
- **实现文件**：`slh_bridge_oneshot_ub.hpp`（循环调 `SlhOneShot::Shake256`）  
- **用核**：**1**  
- **SIM tick**：**202421**（权威）

端到端 device（WOTS / FORS / Sign）：**SIM/CPU** 上 **`SLH_FORS_PRF_BATCH` / `SLH_WOTS_PK_BATCH` 默认 OFF**，继续走标量 OneShot 循环 = 同一条「单核 Batch」策略。  
**NPU（SHAKE-128/192/256）**：`SLH_WOTS_PK_BATCH` **默认 ON**（`XmssNode` 单叶 `Len(n)` 链 ProcessInline；见最优路径结论附录与 [`2026-10-20-FIPS205-WOTS_PK批-全参数总结.md`](2026-10-20-FIPS205-WOTS_PK批-全参数总结.md)）。

### 2.2 单核 Batch 对照矩阵（同日 SIM）

| 单核路径 | 引擎 | tick | vs 最优 |
|----------|------|-----:|--------:|
| **`bridge_oneshot` 无拷贝×35** | N×OneShot+Fast | **202421** | **1×（最优）** |
| `bridge_oneshot` Fast（曾中间拷贝） | N×OneShot | 230304 | +13.8% |
| `bridge` ProcessInline batch=35 | `ProcessInline` 一次 | 245375 | +21.2% |
| FORS leaves OneShot | N×OneShot | ~36.2–36.7万 | 最优 |
| FORS leaves PI batch | `ProcessInline` | ~43.1万 | +19% |
| device WOTS OneShot | N×OneShot | ~2.995M | 最优 |
| device WOTS PI 批 | ProcessInline 挂接 | ~3.51M | +17% |

### 2.3 为何「有 Batch 却不该用 ProcessInline」？

1. **同族摊销是真的，但基线选错了**  
   E1 的「1.77×」= `ProcessInline(N)` vs `N×ProcessInline(1)`，**不能**外推成「快过 OneShot」。

2. **单核上 ProcessInline 单条更重**  
   `ProcessOne` 走 LocalTensor 吸收/挤出；OneShot 直接在 `uint64_t a[25]` 上 xor + `PermuteFast`。SIM 上后者系统性更轻。

3. **批开关挂进 device 后反而变慢**  
   WOTS/FORS 挂 PI 后 Total tick +11%～+23%（见根因笔记）。故默认 OFF。

4. **「Batch 最优」在单核 SIM 上的含义**  
   = **调度上仍可把独立哈希看成一批作业，实现上用最轻的标量引擎串行做完**，而不是换 `KernelShakeGeneral` 批 API。

### 2.4 单核 Batch 何时才考虑 ProcessInline？

**SIM 单核**：仍不满足默认条件 → **Batch = OneShot 循环**。

**NPU（已满足其一）**：端到端 WOTS 全链 PK 批在 Sign-128f 上明确快过标量（stable −11.5% / incubating −15%）→ **NPU n=16 默认开 `SLH_WOTS_PK_BATCH`**。其余条件（压低 `ProcessOne`、统一 UB 批接口）仍后置。

---

## 3. 用核（单核语境）

本笔记两条最优路径均为：

- host / `ICPU_RUN_KF`：**`blockDim = 1`**  
- 核入口：非 0 block 直接 return  
- ProcessInline 内嵌：强制 `blockNum=1`  

→ **实际占用 1 颗 AIV**。  
（`FillShakeTiling` 对 batch=35 会算出 blockDim=9，那是给独立 launch `Process()` 用的；**单核路径会覆盖为 1，不要误读成已用 9 核**。）

---

## 4. 复现（单核）

```bash
cd ascendc-tests/probe-f205-slhdsa-shake-hash-batch

# 单核 Batch 最优
SLH_PROBE=bridge_oneshot SLH_BATCH=35 bash run.sh -r sim -v Ascend910B4

# 单核 Batch 对照（ProcessInline）
SLH_PROBE=bridge SLH_BATCH=35 bash run.sh -r sim -v Ascend910B4

# 单核单用例量级（batch=1）
SLH_PROBE=bridge_oneshot SLH_BATCH=1 bash run.sh -r sim -v Ascend910B4
```

---

## 附录：多核（非本笔记关心点）

`bridge_process`：`Process()` + tiling **9 AIV**（batch=35）。CPU 孪生 PASS；SIM 自检未过。与「单核 Batch 最优」无关，后置。

## 相关笔记

- 总结论：[`2026-10-09-SLH-DSA-最优哈希路径结论.md`](2026-10-09-SLH-DSA-最优哈希路径结论.md)  
- OneShot 公平对照：[`2026-10-09-SLH-DSA-OneShot公平对照.md`](2026-10-09-SLH-DSA-OneShot公平对照.md)  
- WOTS 批变慢根因：[`2026-10-09-SLH-DSA-WOTS批变慢根因.md`](2026-10-09-SLH-DSA-WOTS批变慢根因.md)
