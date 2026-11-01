# ML-KEM 满卡吞吐模型：每核/每 AIV 一算子实例

| 项 | 内容 |
|----|------|
| **性质** | 测量与实现契约（给人读）；对齐打开项 **T23** |
| **刷新** | 2026-09-29（全算子 × 三参数 × aiv+cube 实机表） |
| **代表算子** | **KEM KeyGen / Encaps / Decaps**（Alg.16–18）；512/768/1024 |
| **禁读** | 把「单核 Σus × 20/40」当成已测满卡吞吐；把 Host 串行循环 N 次当成多核并行；**aiv N=40 与 cube N=20 op/s 直接横比** |

---

## 0. 一句话

满卡吞吐 = **一次 launch、`blockDim=N`，每个 AI Core（cube）或每个 AIV（aiv-ntt）各自跑完整的一份算子实例**，I/O 按 `GetBlockIdx()` 步进。  
**不是**在 1 个核上把同一算子串行跑 20/40 次；单核时间 ×N 只作**乐观上界**，不作验收口径。

---

## 1. 两层并行（勿混）

| 层 | 含义 | 现行 Ops12 |
|----|------|------------|
| **算子内并行** | 一份实例内部：MIX 的 1×AIC+2×AIV、prep 双 AIV 分片、poly-batch 等 | 已做；`blockDim` 常为 **1** |
| **多实例并行（本模型 / T23）** | **N 份独立实例** 同时跑；每份有自己的 seed / 输出 / workspace | **未成生产**；本笔记锁契约 |

单算子内「双 AIV 分 Â」**≠**「满卡 40 路 KeyGen」。

---

## 2. 路线与满卡 N

平台按 **910B3** 量级：**≈20 AIC + ≈40 AIV**（具体以实机 `npu-smi` / arch 为准）。

| 路线 | `KERNEL_TYPE` | `blockDim` 语义 | 满卡建议 N | 每「槽」跑什么 |
|------|---------------|-----------------|------------|----------------|
| **cube-ntt** | `MIX_AIC_1_2` | **AI Core（AIC）个数** | **≤20** | 每 AIC 一份完整算子；其内仍 1 Cube + 2 AIV 协作**该份**实例 |
| **aiv-ntt** | `AIV_ONLY` | **AIV block 个数** | **≤40** | 每 AIV 一份完整算子；禁 Cube/CrossCore |

效率：

\[
\eta = \frac{T_{\text{single}}}{T_{\text{multi}}(N)} \le 1
\qquad
\text{op/s}_{\text{chip}} \approx \frac{N}{T_{\text{multi}}(N)}
\]

其中 \(T\) **对外主口径 = Host `T_io`（µs）**（与 §3/F205/DSA 对齐；ΣTD 仅设备分解）。  
实现入口：`examples/stable/ml-kem/...` 的 `MULTI_INST`（默认 1）；满核脚本 `scripts/cannlab/kem_*_fullchip_*_taskdur.sh`。  
\(N\times(1/T_{\text{single}})\) 是理想上界；\(\eta<1\) 来自 SyncAll/带宽/调度等，**必须实测**。

---

## 3. 实现契约（补丁形状）

### 3.1 Host

1. 读 `MULTI_INST=N`（或等价）；`blockDim = N`（超出芯片核数则 clamp）。
2. 为 **每实例** 分配独立：输入 seed / 输出 / per-instance workspace。
3. **共享**只读 LUT（NTT roots/map/gamma 等）可一份。
4. **一次** `ACLRT_LAUNCH_KERNEL` / `ICPU_RUN_KF`；禁止 Host `for i in 1..N` 串行 launch 冒充满卡。
5. 验收：每实例 I/O 各自 vs golden / liboqs；profile 显示 N 路同时占用。

### 3.2 Device（入口）

```text
bid = GetBlockIdx()
if bid >= N: return
指针 += bid * 每实例字节数   // 仅 per-instance 缓冲
Run_one_instance(...)        // 与现网单实例同构
```

- **禁止**在单实例路径里用 `GetBlockIdx()` 做算子内分片时，与多实例步进抢同一含义（内嵌 SHAKE 用 `ProcessInline` 的纪律不变）。
- **cube / MIX**：`SyncAll` 会跨本 launch 全部 AIC 握手；多实例下相位仍正确，但会**耦合**各实例相位耗时——记入 \(\eta\)，勿假装完全无干扰。
- **默认生产路径保持 `blockDim=1`**；多实例只在探针 / 实验壳启用。

### 3.3 明确错误做法

| 错误 | 为何错 |
|------|--------|
| Host 循环 launch N 次 | 测的是串行排队，不是满卡并行 |
| 单核内核 `for (i=0;i<N;i++) KeyGen()` | 仍是 1 路占用；吞吐上界假象 |
| 用 `1e6/(Σus_single/N)` 当满卡 op/s | 隐含 \(\eta=1\)，未测 |
| aiv 路线设 `blockDim=20` 却按「AIC」解读 | AIV_ONLY 的 dim 是 AIV 数；满卡应对齐 **≤40** |

---

## 4. 测量脚本意图（离线备好、有卡再跑）

探针：
- KeyGen aiv/cube：`probe-f203-{aiv,cube}-multi-inst-kem-keygen[-k2|-k3]`
- Encaps aiv/cube：`probe-f203-{aiv,cube}-multi-inst-kem-encaps[-k2|-k3]`
- Decaps aiv/cube：`probe-f203-{aiv,cube}-multi-inst-kem-decaps[-k2|-k3]`

| 脚本 | 角色 |
|------|------|
| [`kem_fullchip_all_params_taskdur.sh`](../../scripts/cannlab/kem_fullchip_all_params_taskdur.sh) | `OPS×PARAMS` 全家桶；默认 aiv+cube |
| [`kem_param_fullchip_multi_inst_taskdur.sh`](../../scripts/cannlab/kem_param_fullchip_multi_inst_taskdur.sh) | 单 OP×PARAM；op/s **个位整数** |
| [`sync_then_run_from_agent.sh fullchip` / `fullchip-ae-cube`](../../scripts/cannlab/sync_then_run_from_agent.sh) | 远端投递 |

---

## 4.1 实机满核点（2026-09-29 · Ascend910B3 · 个位 op/s）

权威表：[qa/2026-09/2026-09-29-DSA-WireV2与KEM全算子满核NPU全量.md](../../qa/2026-09/2026-09-29-DSA-WireV2与KEM全算子满核NPU全量.md)  
TSV：`/opt/cursor/artifacts/qa-20260929-full-npu/kem_fullchip_combined_ops_int.tsv`

| 算子 | 参数 | aiv N=40 op/s | cube N=20 op/s |
|------|------|----------------|-----------------|
| KeyGen | 512 | **141995** | **69262** |
| KeyGen | 768 | **77863** | **42832** |
| KeyGen | 1024 | **47042** | **28306** |
| Encaps | 512 | **78305** | **62566** |
| Encaps | 768 | **47982** | **44103** |
| Encaps | 1024 | **32235** | **30647** |
| Decaps | 512 | **54810** | **33306** |
| Decaps | 768 | **35777** | **23876** |
| Decaps | 1024 | **24598** | **17801** |

η：aiv 约 **0.97–0.99**；cube 约 **0.85–0.96**。

---

## 5. 与既有文档关系

| 文档 | 关系 |
|------|------|
| [`qa/TODO.md`](../../qa/TODO.md) §T23 | 打开项；本笔记 + 2026-09-29 全量纪要收实测 |
| [`ML-KEM-优化技术与性能瓶颈概况.md`](ML-KEM-优化技术与性能瓶颈概况.md) | §2.6 / §4.2「多 AI Core 多实例」指向本契约 |
| Ops12 单实例 Σus 表 | **基线**；满卡数字另列，禁止混表 |

---

**维护**：满卡数字以 `qa/2026-09-29-…全量.md` 与 `results_all_ops_int.tsv` 为准；改概况文 §3 前先对表。
