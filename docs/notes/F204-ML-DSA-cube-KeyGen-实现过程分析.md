# ML-DSA · cube-ntt · KeyGen 实现过程分析（Expand）

**状态**：Expand 定稿（E0/E1/E2 齐 · 2026-10-02；够支撑 W0；W1 待 Cube-INTT）  
**约束**：1 MIX=1 用例；禁用生产 aiv-ntt；须自备 Cube-INTT。  
**参照实现**（只读，不拷进 cube 生产）：

- `examples/incubating/ml-dsa/ml-dsa-{44,65,87}/aiv-ntt/exp-fips204-mldsa-keygen-aiv-ntt-*/`  
- `ascendc-tests/probe-f204-cube-ntt-author/`（`C-DSA-CUBE-NTT`）  
- `examples/stable/ml-kem/ml-kem-*/cube-ntt/stable-*-kem-keygen-cube-ntt-*`（MIX 壳）

---

## 1. 参数对照（KeyGen 实际用到的符号）

| 符号 | 44 | 65 | 87 | KeyGen 使用？ |
|------|----|----|-----|----------------|
| \((k,\ell)\) | (4,4) | (6,5) | (8,7) | ✓ |
| \(\eta\) | 2 | 4 | 2 | ✓ ExpandS |
| \(q,n\) | 8380417, 256 | 同 | 同 | ✓ |
| \(\gamma_1,\gamma_2,\tau,\omega\) | — | — | — | ✗ KeyGen 不用 |
| pk/sk 字节 | 1312 / 2560 | 1952 / 4032 | 2592 / 4896 | ✓ pack |

**禁硬套**：不得把 87 KeyGen 目录改 `(k,l)`/`η` 冒充 44/65；采样 η=4（65）须独立证。

---

## 2. aiv KeyGen 设备数据流（E1 已填；详表见 §E1）

FIPS 204 KeyGen_internal 骨架（与三参数组 `KeyGenInternal` 同构）：

```text
ξ → (ρ, ρ', K)                         # SHAKE256；吸收 (k,ℓ)
ExpandS(ρ') → s1[ℓ], s2[k]             # PolyUniformEta；无引擎 NTT
ŝ1 ← NTT(s1)                           # NttPoly × ℓ（唯一正向引擎调用）
for i in 0..k-1:                       # 按行
  Â[i,*] ← SampleNTT(ρ, nonce)         # PolyUniform/RejUniform；已在 NTT 域，无 NttPoly
  acc ← Σ_j Â[i,j] ◦ ŝ1[j]             # Montgomery 点乘累加（AIV 标量）
  t̃[i] ← Reduce32ThenInvNtt(acc)       # InttPolyPreReduce32 × k（唯一逆向引擎调用）
  (t0,t1) ← Power2Round(Caddq(t̃+s2))   # 标量；禁融 INTT 出口
pk ← (ρ,t1); sk ← (…)                  # CopyWordsToGm ×2
```

| 阶段 | 44 poly | 65 | 87 | 喂满 cube tile=16？ |
|------|---------|-----|-----|---------------------|
| ExpandA 采样（非引擎 NTT） | \(k\ell=16\) | 30 | 56 | 仅 poly **个数**；**不**经 `NttPoly` |
| NTT(s1) 引擎 | \(\ell=4\) | 5 | 7 | **不足**（须 pad 到 16 或接受浪费） |
| INTT(Â◦ŝ1) 引擎 | \(k=4\) | 6 | 8 | **不足** |
| `InttPoly`（无 PreReduce） | **0** | **0** | **0** | KeyGen 未调用（仅包装存在） |
| 点乘 Â◦ŝ1 | \(k\ell\) | 同 | 同 | 偏 AIV；Cube matvec 另议 |

**含义（KEM 式单例）**：引擎热路径只有 **ℓ 次 fwd + k 次 PreReduce∘INTT**；ExpandA 已是 NTT 域采样，**不能**指望它喂满 Cube-NTT tile。s1 NTT / t INTT 小批是单例延迟风险——须「用例内批合并 + pad」，禁止跨例拼。

---

## 3. NTT/INTT 调用点（从 aiv 引擎接口抽象）

统一设备接口（cube 引擎须提供等价语义，禁止链 aiv）：

| API（aiv 名） | KeyGen 实际调用？ | 语义 | cube 替代 |
|---------------|-------------------|------|-----------|
| `NttPoly` | ✓ ×ℓ | 1 poly 正向；≡ pqcrystals NTT `[0,q)` | `CubeNttBatch`（聚批+pad） |
| `InttPoly` | ✗（仅包装） | Gather-INTT 融 f；≡ invntt_tomont∘caddq | **`CubeInttBatch`（Missing）** |
| `InttPolyPreReduce32` | ✓ ×k | Reduce32∘INTT | Cube 批 + 入口 Reduce32 |
| `CopyWordsToGm` | ✓ ×2（pk/sk） | 32B 对齐 MTE3 写出 | 保留（与 NTT 路线无关） |
| `Init` / `Ready` | ✓ 每 launch | 载入 fwd/intt 表 | Cube BAT/digit 自备 Init；禁 aiv 表路径 |

---

## 4. 能力分类

| 类 | 项 |
|----|-----|
| **可复用（已测）** | `C-DSA-CUBE-NTT`；SHAKE/采样/pack 的算法语义（实现须 cube 树自包含或 shared，不链 aiv-ntt） |
| **须重证** | 各参数组 ExpandA/ExpandS 维数；KeyGen 整链 I/O |
| **须新开** | **`C-DSA-CUBE-INTT`**；cube KeyGen MIX 融合壳；可选 Cube matvec |
| **禁** | 生产 `#include` aiv_ntt_engine；双主人共享 AIC |

---

## 5. KEM cube KeyGen 壳（E2 摘要位）

| 模式 | KEM 做法 | DSA 拟态 |
|------|----------|----------|
| 任务类型 | `MIX_AIC_1_2` | 同 |
| 相位 | AIV0 prep → Cube NTT 段 → AIV 收尾 | AIV 采样/pack + Cube NTT/INTT 段 |
| blockDim | 常 1（单例） | 单例 bring-up `blockDim=1`；满核按 AIC 扩 |
| 跨核 | SyncAll / CrossCore 纪律 | 照抄 KEM 审计，禁 SoftSync 误用 |

详表见文末 **§E2**（2026-10-02 subagent）。

---

## 6. Missing 队（本波）

1. **`C-DSA-CUBE-INTT`**（队首 · 阻塞 W2）  
2. graph.yaml candidate：`C-DSA{44,65,87}-KEYGEN-CUBE`  
3. 用例内小批 NTT 合并策略（工程项，非 Γ 节点亦可先记 KB）

---

## 7. 实验证据索引

| 实验 | 结果 | 路径 |
|------|------|------|
| aiv vs cube fwd ½ 门 | B=1 失败；B≥8 对串行 aiv 过门 | `/opt/cursor/artifacts/dsa_ntt_aiv_vs_cube/` |
| E0b cube intt 接线 | **已闭合**：仿 NTT，只换 inverse LUT；同 `ProcessDsaTilePipeline`；CPU+SIM PASS tick **32225** | `probe-f204-cube-intt-author` · `/opt/cursor/artifacts/dsa_cube_keygen_wave/` |
| E1 KeyGen 调用点/tile | **已回填**（subagent · 2026-10-02） | 本文 §E1 |
| E2 KEM cube 壳 | **已回填** | 本文 §E2 |

---

## 8. 结论（Expand）

在禁用 aiv-ntt 的前提下，**KeyGen cube 波的第一刀必须是 Cube-INTT 探针**，不是直接抄 aiv KeyGen 换 NTT 后端。  
单例 KEM 式驻留成立；双主人共享已否决。  
引擎侧每例仅 **ℓ fwd + k PreReduce∘INTT**，且 ℓ,k 均 \<16 → tile 必须 pad；`InttPoly`（无 PreReduce）在 KeyGen **零调用**。

---

## E1 详表（subagent）

**范围**：只读 `examples/incubating/ml-dsa/ml-dsa-{44,65,87}/aiv-ntt/exp-fips204-mldsa-keygen-aiv-ntt-*/`；未改 production kernels。  
**参照参数卡**：`docs/specs/fips204-mldsa{44,65,87}-parameter-card.md`。  
**Cube tile**：`probe-f204-cube-ntt-author` 流水线「每 tile 处理 16 个多项式」（VENDOR_README）。

### E1.1 设备流与引擎包装（三参数组同构）

| 步骤（FIPS / 实现名） | 44 文件:行 | 65 | 87 | 引擎 API |
|----------------------|------------|-----|-----|----------|
| 包装 `NttInPlace` → `NttPoly` | `dsa_gm_keygen.hpp:59-62` | `:59-62` | `:59-62` | `NttPoly` |
| 包装 `InvNttToMont` → `InttPoly` | `:64-67` | `:64-67` | `:64-67` | `InttPoly`（**KeyGen 无调用点**） |
| 包装 `Reduce32ThenInvNtt` → `InttPolyPreReduce32` | `:69-73` | `:69-73` | `:69-73` | `InttPolyPreReduce32` |
| ExpandS `s1`（ℓ×`PolyUniformEta`） | `:282-285` | `:281-284` | `:282-285` | 无 |
| ExpandS `s2`（k×） | `:286-289` | `:285-288` | `:286-289` | 无 |
| **`ŝ1 ← NTT(s1)`** | `:291-295`（`NttInPlace`） | `:290-294` | `:291-295` | **`NttPoly` ×ℓ** |
| 按行 SampleNTT + Â◦ŝ1 累加 | `:297-313` | `:296-312` | `:297-313` | 无（`PolyUniform`+Mont） |
| **`t̃ ← Reduce32∘INTT(acc)`** | `:314` | `:313` | `:314` | **`InttPolyPreReduce32` ×k** |
| Power2Round / Caddq（标量） | `:315-329` | `:314-328` | `:315-329` | 无 |
| pk `CopyWordsToGm` | `:360` | `:359` | `:360` | `CopyWordsToGm` |
| sk `CopyWordsToGm` | `:404` | `:403` | `:404` | `CopyWordsToGm` |

引擎实现（三份同构；以 44 为锚）：

| API | `aiv_ntt_engine.hpp`（44） | 契约 |
|-----|---------------------------|------|
| `Init` | `:38-79` | 载入 fwd roots/map + intt roots/scale/map |
| `NttPoly` | `:85-119` | 栈 poly↔UB；8 级 Gather butterfly；`[0,q)` |
| `InttPoly` | `:125-128` → `InttPolyImpl(false)` | 融 f；≡ invntt_tomont∘caddq |
| `InttPolyPreReduce32` | `:134-137` → `InttPolyImpl(true)` | 入口向量 Reduce32 再 INTT |
| `CopyWordsToGm` | `:147-167` | 32B 对齐 DataCopy；修复 MULTI_INST pk 尾丢 |

Launch 入口（Init 一次 / AIV）：`aiv_mldsa_keygen_gm.cpp:37-49`（44；65/87 同结构，命名空间不同）。

### E1.2 每参数组：调用次数与 tile=16

| 参数组 | \((k,\ell)\) | \(\eta\) | `NttPoly` | `InttPoly` | `InttPolyPreReduce32` | `CopyWordsToGm` |
|--------|--------------|----------|-----------|------------|----------------------|-----------------|
| **44** | (4,4) | 2 | **4** | **0** | **4** | 2 |
| **65** | (6,5) | **4** | **5** | **0** | **6** | 2 |
| **87** | (8,7) | 2 | **7** | **0** | **8** | 2 |

| 阶段 | poly 数（热） | 44 tile 判决 | 65 | 87 |
|------|---------------|--------------|-----|-----|
| ExpandA 采样元素 \(k\ell\) | 16 / 30 / 56 | 个数=16，**非**引擎 NTT | 30→若当批需 2 tile；仍非 NTT | 56→4 tile；仍非 NTT |
| NTT(s1) | ℓ=4 / 5 / 7 | **不足**（4/16）；须 pad | **不足**（5/16） | **不足**（7/16） |
| INTT 行（PreReduce） | k=4 / 6 / 8 | **不足**（4/16） | **不足**（6/16） | **不足**（8/16） |
| 单例内「fwd+intt 合并一锅」？ | 8 / 11 / 15 | 仍 \<16 | 仍 \<16 | 15≈满，差 1；且 fwd/intt **不可混一锅** |

**Tile-feed verdict（KEM 式 1 MIX=1 例）**：

1. **无任何 KeyGen 引擎阶段天然喂满 tile=16**（含 44）。  
2. ExpandA 的 \(k\ell=16\)（仅 44）是采样 poly 个数，**不是** `CubeNttBatch` 输入。  
3. 合法策略：用例内对 ℓ 个 fwd / k 个 intt **分别** `pad→⌈n/16⌉·16`；禁止跨例拼批。  
4. 阻塞：无 **`CubeInttBatch`（含 PreReduce32 语义）** 则无法替换 `InttPolyPreReduce32`。

### E1.3 参数组差异（相对同构骨架）

| 项 | 44 | 65 | 87 | 对 cube-NTT 影响 |
|----|----|----|-----|------------------|
| \((k,\ell)\) | 4,4 | **6,5** | 8,7 | 改变 fwd/intt **次数**与 pad 量 |
| \(\eta\) | 2 | **4** | 2 | **不改** NTT API；改采样/打包 |
| `RejEta` | `<15`→`2-t`（44 `:90-106`） | `<9`→`4-t`（65 `:90-105`） | 同 44 | AIV/SHAKE 侧 |
| `PolyUniformEta` 首轮 squeeze | 1 块 | **2 块**（65 `:145-149`） | 1 块 | 同上 |
| `PolyEtaPack` | 3B/8 coeff · 96B | **1B/2 coeff · 128B**（65 `:156-163`） | 96B | sk 长度 |
| pk / sk | 1312 / 2560 | 1952 / 4032 | 2592 / 4896 | `CopyWordsToGm` 字数 |
| NTT 数学 / 表 | 同 q,n；同 Gather 引擎 | 同 | 同 | cube 表可三组共用 |

**禁硬套**：不得改 87 的 `(k,ℓ)/η` 冒充 44/65；65 的 η=4 路径须独立验收。

### E1.4 Cube 引擎须提供的 API（替换 `aiv_ntt_engine`，禁止 `#include` aiv-ntt）

| 能力 | 最小契约 | 备注 |
|------|----------|------|
| `Init(...)` | 自备 Cube BAT/digit / twiddle；**不**消费 aiv Gather 表 | 可参考 `C-DSA-CUBE-NTT`，须自包含 |
| `CubeNttBatch(polys, B)` | ≡ `NttPoly`×B；B 宜为 16 倍数（调用方 pad） | 正向探针可升 |
| `CubeInttBatch(polys, B)` | ≡ `InttPoly`（融 mont(f)/caddq） | **Missing · W1 队首** |
| `CubeInttBatchPreReduce32` 或批前钩子 | ≡ `InttPolyPreReduce32`（KeyGen **实际**入口） | 可拆 Reduce32 + InttBatch |
| `CopyWordsToGm`（或等价） | pk/sk 整包装盘 | 可放业务壳 |
| 禁依赖 | `Gather` aiv 表、`vendor/aiv_ntt/**`、双主人共享 AIC | 战役硬约束 |

建议适配（cube 树内）：

```text
NttInPlace_batch(ŝ1[0..ℓ))        → CubeNttBatch(pad16(ℓ))
Reduce32ThenInvNtt_batch(t[0..k)) → CubeInttBatchPreReduce32(pad16(k))
```

现行 aiv 为 **逐 poly 串行**；cube 应改为 **一次批**，否则 tile 永不满。

### E1.5 证据摘要

| 结论 | 证据 |
|------|------|
| 唯二引擎变换 | `NttInPlace` @ `:291+`；`Reduce32ThenInvNtt` @ `:314`（44；65/87 ±1） |
| `InttPoly` 死包装 | KeyGen `include/` 无 `InvNttToMont(` 调用 |
| 调用次数 44/65/87 | 4/0/4；5/0/6；7/0/8（Ntt / Intt / PreReduce） |
| tile 不满 | max(ℓ,k)≤8 \<16 |
| η=4 仅 65 | `params.hpp` `kEta=4`；`RejEta`/`PolyEtaPackLocal` 分叉 |

---

## E2 KEM cube 壳（subagent）

**范围（只读审计，不抄码进 DSA 树）**：

- 主读：`examples/stable/ml-kem/ml-kem-512/cube-ntt/stable-fips203-mlkem-kem-keygen-cube-ntt-k2/`（`kk_fused_1.cpp` + `kg_*_phase.hpp` + `kg_mmad_phase.hpp` + `kg_aiv_bodies.hpp` + `kem_tail_device.hpp` + `main.cpp` / `LAYOUT.md`）
- 对照：`…/ml-kem-768/…/stable-…-kem-keygen-cube-ntt-k3/`（壳同构；`k`/`NTT_BENCH`/`η1` 不同）
- 吞吐契约：[`ML-KEM-满卡多实例吞吐模型.md`](ML-KEM-满卡多实例吞吐模型.md)；战役钉死：[`F204-ML-DSA-cube-ntt-KEM式驻留与实验战役.md`](F204-ML-DSA-cube-ntt-KEM式驻留与实验战役.md)

### E2.1 MIX 壳：`KERNEL_TASK_TYPE` 与角色分工

| 项 | KEM cube KeyGen（512/768 stable） |
|----|-----------------------------------|
| 任务类型 | `KERNEL_TASK_TYPE_DEFAULT(KERNEL_TYPE_MIX_AIC_1_2)`（`kk_fused_1` 入口） |
| Host launch | **1**（`ACLRT_LAUNCH` / `ICPU_RUN_KF`）；禁 Host mid-sync 当设备屏障 |
| `blockDim` | **`kMixBlockDim = 1`**（单例生产默认）；满卡多实例另模型：`blockDim=N≤AIC`，非本壳默认 |
| 子核判别 | `AIC = (GetSubBlockNum()==1)`；AIV：`!AIC`，`subBlockID = GetSubBlockIdx()`（0/1） |

| 核 | Phase0 prep | cube-ntt 段 | DotEncode / pack | KEM FO 尾 |
|----|-------------|-------------|------------------|-----------|
| **AIV0** | 执行：G(d)→ρ‖σ；SampleNTT Â；PRF+CBD→ŝ/ê；写 ρ | 与 AIV1 对称进 Split/Merge | **仅 AIV0** `KgDotEncodeImpl` | **仅 AIV0** `KemTailRun` |
| **AIV1** | **空转**（等外层 SyncAll） | Split/Merge 半边 | 空转 | 空转 |
| **AIC** | **空转** | `AicMmad` 矩阵乘（flag 握手） | 空转 | 空转 |

设备流（512 `LAYOUT.md` / `kk_fused_1` 注释，768 同形）：

```text
AIV0: Phase0 prep
ALL:  SyncAll()                    // CrossCore Wait 环外
MIX:  cube-ntt(ŝ) → SyncAll → cube-ntt(ê) → SyncAll → DotEncode(AIV0)
AIV0: kem_tail（无新 CrossCore）
```

### E2.2 SyncAll / CrossCore 纪律

| 规则 | 做法 |
|------|------|
| **相位墙** | prep↔compute、两次 NTT 之间、NTT↔DotEncode：用 **`AscendC::SyncAll()`** |
| **Cube 内握手** | 仅 `kg_mmad_phase::RunCannNttPhase`：`CrossCoreSetFlag/WaitFlag<2, PIPE_MTE2>`，状态机 flag ∈ **{1,2,3}** = `AIV_SPLIT` / `AIC_MMAD` / `AIV_MERGE` |
| **禁止** | SoftSync；GATE 4/8；**Wait 环内 SyncAll**；Host mid-sync；kem_tail 另起 CrossCore |
| **进入约定** | 每次 `RunCannNttPhase`：**AIC + 双 AIV 必须同时进入**；阶段间 SyncAll 由调用方（`kg_compute_phase`）负责 |

### E2.3 NTT 如何调用（batch / tile / blockDim）

| 项 | 512 (k2) | 768 (k3) | 备注 |
|----|----------|----------|------|
| 调用点 | `RunCannNttPhase(sNtt,sIn,…)` 再 `…(eNtt,eIn,…)` | 同 | KeyGen **仅正向**；无设备 `M4_intt` 路径 |
| Host LUT | `input/M4_ntt.bin` 填入 `ws_ntt` 前部 | 同 | 方向由 Host 选 M4_ntt vs M4_intt；**本 KeyGen 只喂 ntt** |
| `tiling.bench` / `NTT_BENCH` | **2**（= k；ŝ 与 ê 各一次批） | **3** | `main` 校验 `srcFileSize == k·N·4` |
| 内核 tile | Kyber：`max_kernel_bench_tile_kyber=64`；`q==3329` 走 `AivSplit2`/`AivMergeKyber`（2-digit） | 同引擎 | bench≤64 时单 tile 吃完 |
| AIC 几何 | `AicMmad((q==3329?2:4)*tileBench, n, n)` | 同 | DSA `q=8380417` 须走非 Kyber 4-digit 支路 |
| 算子内并行 | prep 在融合壳里 **单 AIV0**（`F203_*_BLOCK_DIM=1`）；cube 段双 AIV 协作**同一实例** | 同 | ≠ 满卡多实例 |

`RunCannNttPhase` 注释写明可做「正向或逆向」：同一 FSM，**换 Host 预置的 M4 根矩阵**即可；KEM KeyGen **业务上不调 INTT**（t̂ 留在 NTT 域 ByteEncode）。

### E2.4 DSA 应抄 vs 须重设计

| 类别 | 内容 |
|------|------|
| **应抄（壳纪律 / 驻留）** | `MIX_AIC_1_2`；1 MIX≈1 用例；单例 `blockDim=1`；AIV0 独占采样/pack/尾；AIC+双 AIV 同进 cube 段；SyncAll 在 Wait 环外；CrossCore 仅 flag 1/2/3；单 Host launch；禁 SoftSync / GATE4/8 / 双主人共享 AIC |
| **可参照形状、禁止 verbatim 搬 KEM 路径** | 「prep → SyncAll → 若干 `Run*NttPhase` → SyncAll → AIV0 业务」相位骨架；workspace 按 `bench` 切 tile；Host 只 H2D 种子+LUT、D2H 最终 pk/sk |
| **须重设计（密码学面）** | ExpandA / ExpandS / Power2Round / pack 字节；\((k,\ell),\eta,q\)；**ŝ1 正向 NTT（ℓ）+ Â◦ŝ1 后 INTT（k）** — KEM KeyGen **无 INTT** |
| **须新开（阻塞）** | **`C-DSA-CUBE-INTT`**（DSA BAT、q=8380417）；生产路径禁链 aiv-ntt；小批 ℓ/k&lt;16 须用例内合并/pad，勿跨例拼批 |
| **禁** | 从 `examples/frozen/**` 或 KEM vendor 探针 **抄实现进 DSA 树**；把 KEM `q=3329` Kyber 2-digit merge 当 DSA 默认；假绿「只换 NTT 后端」而无 INTT |

### E2.5 对 W1/W2 的直接含义

1. W1 探针优先证 **Cube-INTT** 与 golden 模 q；壳可先用 KEM 式 SyncAll/CrossCore 审计表，但引擎须 DSA 自备。  
2. W2 KeyGen 业务：照抄 **相位与角色表**，不照抄 SampleNTT/CBD/DotEncode 积木；INTT 段插入在「点乘之后、Power2Round 之前」，仍满足「AIC+双 AIV 同进 + 外层 SyncAll」。  
3. 满卡吞吐按 AIC 槽（≤20），与 KEM cube 契约一致；勿按 AIV=40 设计 DSA cube。
