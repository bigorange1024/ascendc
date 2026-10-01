# ML-DSA Sign · NPU 多次平均与 κ 口径（44/65/87 通用）

**日期**：2026-10-01  
**适用**：Device `Sign_internal` 上机 lean ΣTD；**不限** 44——65/87 同样有拒绝采样 κ 波动。  
**主指标**：lean `msprof` **Σ Task Duration (µs)**；**禁止** host `[wall_sec]` 冒充 NPU。  
**参照**：公平 κ=1 云侧对照 [`F204-ML-DSA-Sign-公平κ1对照.md`](F204-ML-DSA-Sign-公平κ1对照.md)；满核 MULTI_INST 脚本 `scripts/cannlab/dsa87_stable_incubating_multi_inst_npu.sh`。

---

## 0. 先分清三种「多次」

| 名字 | 改什么 | 平均掉什么 | **平均不掉** |
|------|--------|------------|--------------|
| **同向量 ×R** | 同一 `tcId` / 同一 rnd 再 launch R 次 | 测量噪声（msprof / 调度毛刺） | **κ**（确定性向量 κ 固定） |
| **多向量 / 多样本 κ** | 换 ACVP `tcId`，或 hedged 换 rnd | **κ 运气** + 测量噪声 | — |
| **MULTI_INST=N** | `blockDim=N` 每核一份**相同**用例 | （吞吐/η） | **κ**（N 份 κ 相同） |

→ 「跑多次取平均」若只对**默认首向量**循环，**解决不了** 44 假慢于 65 这类问题。  
→ 跨参数组比较，必须 **显式处理 κ**（对齐或入平均），不能只报一个幸运/倒霉向量。

---

## 1. 推荐交付：两档数字一起报

每个参数组 Sign 上机至少交两档（KeyGen/Verify 见 §5）：

### A. 公平档（工程对照 · 消掉 κ）

- **输入**：各参数组预扫好的 **κ=1** ACVP internal·det 向量（已有例：44=`tc108`，65=`tc136`；87 同法扫）。  
- **跑法**：`ACVP_TC_ID=<tc>` · `MULTI_INST=1` · lean msprof **R=5**（同向量）。  
- **报表**：mean / median / min / max ΣTD；附 `tcId`、`κ=1`、`expandA_polys=k·ℓ`。  
- **用途**：跨 44/65/87 **是否「算法规模合理」**；和 liboqs 相对序对照。

### B. 典型档（交付体感 · 含 κ 分布）

- **输入**：该参数组 ACVP internal·det **全套**（当前每组 **15** 条）或至少 **≥10** 条。  
- **跑法**：每条向量 **1×** lean（卡时紧）；卡时松则每条 **R=3** 再对向量取 median。  
- **必记列**：`param, tcId, κ, ΣTD_us, status`  
  - κ：Device `[SIGN_PROFILE] rounds=`（建议 65/87 同样埋点），或上机前 Host/ref 预表（与 `acvp-sign-kappa-hist.json` 同法）。  
- **报表**（每个参数组一行汇总）：
  - `mean(ΣTD)`、`median(ΣTD)`、`p90(ΣTD)`
  - `mean(κ)`、`median(κ)`
  - 可选归一：`mean(ΣTD / κ)`、`mean(ΣTD / (k·ℓ·κ))`（解释 Device 环内 ExpandA）
- **用途**：「用户随机消息大概多慢」；**禁止**只用 B 的单点去和 A 的 κ=1 横比却不说明。

### C. 满核档（★吞吐主口径 · 对齐 GPU 论文）

**不要**为了吞吐把 Sign 在 Host 上串行循环几千次。NPU 上「跑很多次」= **一次 launch 里并行 N 份**（与 KEM/DSA-87 已交付相同）。

| 步骤 | 命令/动作 | 次数 |
|------|-----------|-----:|
| 1 | 选定代表向量（写明 `tcId`+`κ`；建议再加 1 条 κ≈median） | — |
| 2 | `MULTI_INST=1` 正确性 + **1×** lean msprof | 1 |
| 3 | `MULTI_INST=40` 正确性 + **1×** lean msprof | 1 |
| 4 | （可选稳测量）步骤 2–3 各再重复 **R=3**，对 ΣTD 取 median | ≤6 |

公式（与 `qa/active_metrics_summary` B3a 一致）：

```text
ops/s = round( N / (ΣTD_us × 10⁻⁶) )     # 个位整数
η     = ΣTD(N=1) / ΣTD(N)                 # 满核效率；≈1 表示近理想并行
摊销µs/签 = ΣTD_us / N
```

- **1 次满核 lean 就等于并行完成了 N=40 次 Sign**，不是串行 40 次。  
- 与 liboqs `speed_sig` 不同：liboqs 是单核长时间循环取 mean µs；我们主表报 **满核 ops/s**。  
- κ：同一 `MULTI_INST` 批内输入相同 → κ 相同；吞吐主表钉一条代表 κ，另用 §1.B 或下面「κ 扫几点」补体感。

**κ 对吞吐的便宜补测（仍很少 launch）**：

| κ 档 | 选向量 | mi=40 lean |
|------|--------|----------:|
| 低（1） | 公平 κ=1 | 1 |
| 中（≈median，ACVP 常为 4） | hist 里 κ=4 一条 | 1 |
| 高（p90） | hist 高 κ 一条 | 1 |

→ 总共 **约 3 次满核 lean** 即可画「吞吐随 κ」；**不必** 15×40 或几千次。

**前提**：探针/`examples` 已注入 `MULTI_INST`（87 stable/incubating **已有**；44/65 Device 探针现仍 `blockDim=1`，上机前须按 87 同款补多实例，否则只能报单核 ops/s=`1e6/ΣTD`）。

---

## 2. 上机操作清单（单参数组）

```text
1. Host/云侧：扫 ACVP internal·det → kappa_hist.json（每 tc 的 κ）
2. 选出 κ=1 代表向量 → 公平档 A
3. NPU（CANNLab）：
   - 编一次探针（SIGN_NTT=aiv）
   - for tc in TCs:
       ACVP_TC_ID=$tc bash run.sh -r npu   # 正确性 + 写 sig
       # 对需要性能的 tc：lean msprof --application=./ascendc_kernels_bbit
   - 公平档：仅 κ=1 那条再 lean ×R=5
4. 汇总 TSV → 写入 qa/active_metrics_summary（Sign 行注明 κ 口径）
```

环境变量（探针已部分具备）：

| 变量 | 作用 |
|------|------|
| `ACVP_TC_ID` | `gen_data.py` 选向量（44/65 已支持；87 同款补上） |
| `MULTI_INST` | 满核并行份数（≠ κ 平均） |
| `SIGN_NTT=aiv\|scalar` | 路径对照 |

卡时建议（单卡）：

| 档 | 约略 launch 次数 | 说明 |
|----|----------------:|------|
| A 公平 | 5 | 一向量 ×R |
| B 典型 | 15（或 15×3） | 全 ACVP det |
| C 满核 | 2 | mi=1 + mi=40 |
| **合计参考** | **~25–50** lean | 三角参数组 ×3 再乘 |

---

## 3. 统计怎么写（避免再踩坑）

1. **禁止**用「默认首向量单次 ΣTD」做 44 vs 65 vs 87 结论。  
2. **横比参数组**时优先：  
   - 同 κ（档 A），或  
   - 同口径 `median(ΣTD)` + 同报 `mean(κ)`（档 B）。  
3. Device 在缓存 Â 之前：`ΣTD ≈ c·κ·(k·ℓ) + …`；档 B 若只报 mean(ΣTD) 会被高 κ 尾巴拉高——故同时报 **median** 与 **mean(ΣTD/κ)**。  
4. 与 liboqs 比相对序：用档 A 或档 B 的 median；liboqs 本身是 ExpandA×1，Device 环内 ExpandA 时高 κ 会相对 liboqs **更亏**。  
5. 正确性：每条向量仍要对拍 ACVP `sig`（det）；hedged 多样本若无 golden，只采 ΣTD + 自洽 verify，不进 ACVP 正确性栏。

---

## 4. 可选：hedged 采样 κ（进阶）

若要在**固定 sk** 上采样 κ 分布：每轮换 `rnd.bin`（非全 0），Host 先跑出期望 sig 或只做 Verify 自洽。  

- 优点：一条 sk 即可画 κ 直方图。  
- 缺点：无现成 ACVP golden；脚本要比 det 向量扫更重。  
- **首轮上机建议先做 det 多向量（§1.B）**，hedged 作加分项。

---

## 5. KeyGen / Verify 要不要同一套？

| 算子 | κ 问题 | 多次平均建议 |
|------|--------|--------------|
| **KeyGen** | 无 Sign 式 κ | 同向量 ×R=3～5 lean 即可；MULTI_INST 测吞吐 |
| **Sign** | **有** | **必须** §1 A+B |
| **Verify** | 无 κ；有 accept/reject 路径 | accept/reject **分行**；各路径同向量 ×R；不必扫 15 条除非正确性门禁 |

---

## 6. 脚本落点（待上机时实现 · 未写码）

建议新脚本（勿塞进已 Stop 的 CT）：

`scripts/cannlab/dsa_sign_kappa_avg_npu.sh`

- 入参：`PARAM={44,65,87}` `MODE={fair,sweep,fullchip}`  
- 读 `qa/artifacts/acvp-sign-kappa-hist-{param}.json`  
- 调对应 `probe-f204-aiv-ntt-sign-device-{param}`  
- 输出：`$OUT/results.tsv` + `SUMMARY.md`（含 mean/median/p90 与 κ 列）

现成可复用：lean 抽取逻辑见 `dsa87_stable_incubating_multi_inst_npu.sh` 的 `extract_taskdur`。

---

## 7. 一句话

**同向量多跑 = 稳测量；多向量（记 κ）= 平均拒绝采样运气；MULTI_INST = 测并行。**  
**已拍板上机吞吐契约（2026-10-01）**：`1 launch × MULTI_INST=N × RUN_ITERS=R`（核内串行 R）；incubating 44/65 Sign 已按此写好。
