# Cube / 多核 · 上机优化实验计划（定稿草案）

| 项 | 内容 |
|----|------|
| **状态** | **EXIT** · Cube KEM 512/768/1024 双 AIV 收口 · 多核 KEM 512/768/1024 FULLCHIP · DSA-cube/shard 书面 EXHAUST |
| **前置** | 单 AIV MI=1 大战序 **STOP_SUCCESS**（KEM×9 P3-S；DSA×9 EXHAUST） |
| **导演** | Experimental Director（`bc-1b48aba0-b268-5bf4-82f8-f16eddacb8ad`） |
| **单 AIV 收官** | [`rg-950-pqc-mi1-战役INDEX.md`](rg-950-pqc-mi1-战役INDEX.md) · [`rg-950-pqc-mi1-日报-2026-11-09.md`](rg-950-pqc-mi1-日报-2026-11-09.md) |
| **平台 KB** | [`kb-pqc-opt-950PR.md`](kb-pqc-opt-950PR.md) |
| **刷新** | 2026-11-10 · 导演+主控共创 |

过程节奏仍继承单 AIV：`读 KB/RG → TASK → 认可 → 上机 → FEEDBACK → 刷 KB/RG`；**一刀一反馈**；禁混表结案。

---

## 1. 决议表

| 项 | 拍板 |
|----|------|
| **平行战役** | **两条分账**：`rg-950-cube-mi1` · `rg-950-multicore`（分 KB / 分 RG / 分表） |
| **Cube 首载体** | **Encaps-768 · cube-ntt · MI=1** · `ascend950-tests/probe-stable-ops-950/ml-kem/ml-kem-768/cube-ntt/stable-fips203-mlkem-kem-encaps-cube-ntt-k3` |
| **多核首载体** | **Encaps-768 · aiv-ntt · mc950 满核多实例**（`MULTI_INST=56`，每核 1 份）；batch 树只读对照 |
| **Cube TARGET** | 相对本树 cube B00：e2e ΣTD ≥**10%** · brick ≥**20%** · VERIFY PASS |
| **多核 TARGET** | 相对同 N 基线：ops/s ≥**+15%** · VERIFY 绿；旁注 η（勿当主结案） |
| **N_MAX** | 各战役建议波次预算 ≈**12** 刀（含失败）；用尽或无新假设 → EXHAUST |
| **KEM vs DSA** | **先 KEM 后 DSA**；DSA 必须带 **新 ExpandA（或 44 新墙）假设** 才开 R |
| **禁令** | sed-port · 首刀拆 MIX/整换 Tag5T · merge-batch-tree · Mont drop-in 当 KEM basemul · 单核 SHAKE ExpandA-VF / Â-GM 缓存盲复用 · ops/s↔ΣTD 混表 |

**已有载体**

| 类 | 路径 |
|----|------|
| Cube KEM/DSA | `probe-stable-ops-950/**/cube-ntt/` |
| DSA shard | `probe-stable-ops-950/ml-dsa/**/aiv-ntt-shard/` |
| Batch 对照 | `probe-f203-mlkem-batch-950` · `probe-f204-mldsa-batch-950`（**禁 merge**） |

---

## 2. 从单 AIV 继承 / 不继承

| 继承 | 不继承 |
|------|--------|
| B00→切开→R/H→刷 KB/RG 节奏 | 「cube/多核墙序 ≡ aiv」而跳过 B01 |
| KEM：**Barrett packed basemul VF** 积木 + 禁 Mont drop-in | 整包 merge 批处理树 |
| 假绿三问；探针差分 ≠ brick | 拆 MIX 赌 VF |
| ΣTD / T_pipe / ops/s **分表** | 用满核 η 或 batch ops/s 冒充 cube MI=1 |
| 44≠65 墙序（先探针） | DSA：单核 ExpandA 死路盲复用 |

人话：KEM 赢在 **同构 basemul RegTensor**；DSA 卡在 **ExpandA**。Cube/多核要 **重切墙**，积木可借、结论不可抄。

---

## 3. Cube 战役（`rg-950-cube-mi1`）

**主口径**：单实例 **MI=1 ΣTD**（MIX/Cube 路径）。  
**假设**：AIV 侧 û/basemul 仍可能吃 Barrett VF；Cube/握手可能成为新墙 → 必须 B01。

### 3.1 路线

| 路线 | 含义 |
|------|------|
| **B** | 剖面 + 最小改 / 书面切 R 或 H |
| **R** | 挂 Barrett VF（或其它本树对拍 VF）；禁 Mont drop-in |
| **H** | 壳 / Pipe / CrossCore 握手收窄（高风险，须 sync 意识） |

### 3.2 实验列表

| ID | 路线 | 输入 | 预期 | 成功 → | 失败 → |
|----|------|------|------|--------|--------|
| **C-E768-B00** | B | Encaps-768 cube MI=1 | 锁 ΣTD₀（史注≈420µs 仅旁注） | C-E768-B01 | BLOCKED→用户 |
| **C-E768-B01** | B | 早退/分段：AIV vs Cube vs 握手 | 墙序表；书面「能否挂 R_U」 | C-E768-R-u 或 C-E768-H01 | C-E768-B01b |
| **C-E768-B01b** | B | 同墙收紧 | 同 B01 | 同 B01 | R 或 H |
| **C-E768-R-u** | R | Barrett packed VF → cube 树 basemul | brick≥20% ∧ e2e≥10% ∧ VERIFY | **P3-S** → C-D768-B00 | C-E768-R-ub / H |
| **C-E768-H01** | H | 握手/Pipe 壳 | 段耗时↓ | e2e达标→P3-S；否则回 R | EXHAUST 壳 |
| **C-D768-B00** | B | Decaps-768 cube | 锁 ΣTD₀ | C-D768-R-u（短波） | BLOCKED |
| **C-D768-R-u** | R | 移植 D_R_U 同构 | P3-S | C-K768-B00 | EXHAUST→仍开 KG |
| **C-K768-B00/R-u** | B/R | KeyGen-768 cube | 短波同 Encaps | →C-E512 短波… | EXHAUST→DSA-cube |
| **C-E512/C-E1024…** | B/R | 参数组短波 | 同 aiv 扩参模式 | 下一参数/算子 | EXHAUST |
| **C-DSA65-B00** | B | Sign-65 cube MI=1 | 锁 ΣTD₀；墙是否仍 ExpandA | C-DSA65-B01 | BLOCKED |
| **C-DSA65-B01** | B | 细切 | **新** ExpandA/矩阵假设 **或** 书面 EXHAUST | R-new / 转 44·87 | **禁**盲复用 aiv 死路 |
| **C-S65-A-*** | R | 双 AIV 行分片 ExpandA（B00→P01→B00d→H1） | 对 B00d e2e≥10% ∧ brick≥40% | **H1=P3-S（+15.41%）** · 见 `rg-950-dsa65-cube-expanda-kb.md` · 停等 Director | 禁重开单 AIV VF/缓存 |

---

## 4. 多核战役（`rg-950-multicore`）

**强制分叉（三子线）**

| 子线 | 树 / 模式 | 主口径 | 含义 |
|------|-----------|--------|------|
| **M-full** | `probe-stable-ops-950` + mc950（AIV×56 / Cube×28） | **ops/s** + η；旁注单核 ΣTD | 满核每核一份用例 |
| **M-shard** | `aiv-ntt-shard`（如 Sign-65 N=16） | **T_pipe** | DSA 分片延迟（非满核 ops/s） |
| **M-batch** | `probe-f203/f204-*-batch-950` | **ops/s**（Host independent_batch） | **只读对照**；禁 merge 进 probe-stable |

### 4.1 实验列表（主线 M-full + 旁路）

| ID | 路线 | 输入 | 预期 | 成功 → | 失败 → |
|----|------|------|------|--------|--------|
| **M-E768-B00** | B | Encaps-768 aiv **N=56**；生产宏（含 R_U=1） | 锁 ops/s₀、η、VERIFY | M-E768-B01 | BLOCKED |
| **M-E768-B01** | B | 对照：N=1 ΣTD / 关 R_U / 同 N | 归因：算力 vs 同步/调度 | M-E768-H 或 M-E768-R | 书面 FULLCHIP_BASELINE |
| **M-E768-H** | H | 满核同步/调度壳 | ops/s≥+15% | →M-D768-B00 | EXHAUST→M-shard / M-batch 报表 |
| **M-D768-B00…** | B | Decaps/KeyGen 满核短波 | 同 Encaps 纪律 | 下一算子 | EXHAUST |
| **M-S65-SH-B00** | B | Sign-65 **a-shard N=16** | 锁 T_pipe₀ | 细切 + **新** ExpandA 并行假设 | EXHAUST |
| **M-BAT-REF** | — | batch 树只读同语义对照 | 报表「batch≠stable 收益」 | 指导接口/积木选型 | **不**结案 stable |

DSA 多核：**优先**「多 AIV 切 ExpandA/行块」新假设；禁止把单核 SHAKE-VF / Â-GM 缓存当首刀。

---

## 5. 推荐上机顺序（开卡后前 8 刀）

| # | TASK_ID | 战役 | 意图 |
|---|---------|------|------|
| 1 | **C-E768-B00** | Cube | 锁 cube Encaps ΣTD₀ |
| 2 | **C-E768-B01** | Cube | 切 AIV/Cube/握手墙 |
| 3 | **C-E768-R-u** | Cube | Barrett VF 挂接冲 P3-S |
| 4 | **C-D768-B00**（或短波 R-u） | Cube | Decaps 扩波 |
| 5 | **M-E768-B00** | Multicore | 满核 N=56 锁 ops/s₀ |
| 6 | **M-E768-B01** | Multicore | 对照归因 |
| 7 | **C-K768-B00/R-u** 或 **M-D768-B00** | 交错 | 保机时覆盖 |
| 8 | **C-DSA65-B00** 或 **M-S65-SH-B00** | DSA 开波 | 仅剖面；R 须新假设 |

机时可 **Cube 与 Multicore 交错**，但 **禁止同轮双 NPU 傻等**；一刀一反馈。

---

## 6. STOP 条件

| 态 | 条件 |
|----|------|
| **P3-S**（Cube） | 该算子 e2e≥10% ∧ brick≥20% ∧ VERIFY ∧ 未破禁令 |
| **P3-S**（Multicore M-full） | ops/s≥+15% ∧ VERIFY；ΣTD 仅旁注 |
| **EXHAUST** | 分支树走完，或 DSA「无新 ExpandA/墙假设」书面 |
| **大战收官** | Cube KEM 768×3（及约定扩参）退出 + Multicore KEM 满核主线退出；DSA 可另波 |
| **禁止** | 无新假设复烧 ExpandA 死路；混表结案 |

---

## 7. 落盘与开卡

| 资产 | 路径 |
|------|------|
| **本计划** | `docs/notes/rg-950-cube-multicore-实验计划.md` |
| **战役 KB（开卡后建）** | `rg-950-cube-mi1-kb.md` · `rg-950-multicore-kb.md` |
| **RG（开卡后建）** | `docs/specs/reasoning-graphs/rg-950-cube-mi1.yaml` · `rg-950-multicore.yaml` |

**开卡第一动作**：导演发 **C-E768-B00**（勿跳过 B 直接 R）。本文件更新前 **不下发 TASK**。
