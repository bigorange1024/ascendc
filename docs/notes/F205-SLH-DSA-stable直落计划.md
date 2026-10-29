# FIPS 205 SLH-DSA · 跳过 incubating 直落 stable 计划

**日期**：2026-10-11  
**诉求**：不做 incubating 长预研，直接落 `examples/stable/` 的 FIPS 205 算子；测 **单用例 / Batch**，以及 **单核 / 满核** 性能。  
**状态**：方案（待用户钉范围后开工）  
**约束**：`AGENTS.md` 写明 stable **只能从活跃 exp 复制晋级**；本计划用「同日薄晋级」满足形式，实质跳过 incubating 研究周。

---

## 0. 先钉死的语义（避免混表）

仓库里「batch / 单核 / 满核」对 SLH 必须拆成两轴，**禁止**混读：

| 轴 | 含义 | 环境变量 / 口径 | 对标 |
|----|------|-----------------|------|
| **A. 业务形态** | 单用例 vs **端到端每核 K 签名** | `BATCH_INST=1` vs `K`（一次 launch 每核完成 K 份完整 Sign；批哈希服务于这 K 份 σ） | incubating Sign `BATCH_INST` |
| **A′. 旁证** | 核内批哈希微基准 | HashF/WOTS/FORS `batch=35`（**不作**表 B 主口径） | Hash-batch 探针 |
| **B. 多实例并行** | 单核 vs 满核 | `MULTI_INST=1` vs `MULTI_INST=40`：`blockDim=N` | ML-DSA stable AIV |

**门禁（2026-10-13）**：端到端 BATCH Sign **排除 SIM**（全量 Sign camodel ≫ Verify，8h+ 无收尾属预期过重）；**CPU → NPU 直接上机**。

性能主指标（与 `qa/pqc_operators_perf_910B3.md` 一致）：

- 单实例：`op/s = 1e6 / ΣTD`
- 满核：`op/s = N / (ΣTD × 1e-6)`，`η = T(N=1) / T(N)`  
- **禁** host `wall_sec`；**禁** `T(1)/N` 假装满核

产品锁定（已有 SHA2/SHAKE 结论）：

- 哈希路径默认 **单 AIV · N× OneShot**（SHAKE=`PermuteFast`；SHA2=`HashF`/标量）  
- **不做** 单实例跨 AIV 分片；满核 = 多实例复制，不是把一条 Sign 拆到 40 核

---

## 1. 与门禁的合规做法（「跳过 incubating」）

硬规则：stable 须从 `exp-*` 复制。推荐 **同日薄晋级**（实质跳过预研）：

```text
ascendc-tests/probe-f205-slhdsa-*-device   （已有证据）
        │ 一次性 vendor 进树（切断外链，SELF_CONTAINED）
        ▼
examples/incubating/slh-dsa/.../exp-fips205-slhdsa-*-aiv-*   （薄壳，可当日删或保留）
        │ CPU+SIM 绿 + NPU 单核绿（门禁最小集）
        ▼ 复制改名前缀
examples/stable/slh-dsa/.../stable-fips205-slhdsa-*-aiv-*
```

若用户**明确书面授权**「FIPS205 允许以 probe 为晋级源、不经 incubating 目录」，则可把 probe → stable 一步复制，并在 `STATUS.md` / `AGENTS.md` 记例外。默认仍走薄晋级，少改 Rule。

`examples/` 写码还须本目录 **活跃 customspec**（`*-实现方案-customspec.tex/.pdf`）——stable 落树时从 ML-DSA 模板裁一版 SLH 即可。

---

## 2. 建议范围（分波，避免一次铺 6×3×2）

### 波次 0 — 目录与模板（0.5–1 天）

```text
examples/stable/slh-dsa/
├── INDEX.md
├── shake/
│   └── slh-dsa-shake-128f/aiv/
│       ├── stable-fips205-slhdsa-keygen-aiv-128f/
│       ├── stable-fips205-slhdsa-sign-aiv-128f/
│       └── stable-fips205-slhdsa-verify-aiv-128f/
└── sha2/          # 波次 2
    └── …
```

模板抄自：`examples/stable/ml-dsa/.../stable-fips204-mldsa-*-aiv-ntt-87/` 的 Host/`MULTI_INST`/run.sh/msprof 壳；业务核来自：

| 族 | 源探针 | 库 |
|----|--------|-----|
| SHAKE | `probe-f205-slhdsa-shake-device` | `library/shared/{shake_xof,keccak_f1600}_kernel` |
| SHA2 | `probe-f205-slhdsa-sha2-device` | `library/shared/sha2_kernel` |

另可选 **HashF Bridge** stable 微算子（测 batch=1/35）：源 `probe-f205-slhdsa-*-hash-batch`——与端到端分开建目录，避免 Sign ΣTD 与 HashF ΣTD 混表。

### 波次 1 — SHAKE-128f/s · KeyGen/Sign/Verify（优先）

理由：NPU lean 已有（stamp `slhdsa_npu_lean_20261008T094652Z`）；最优哈希路径已锁；端到端 vs liboqs 证据最全。

| 算子 | 单核单用例 | 满核 | Batch（核内） |
|------|------------|------|----------------|
| KeyGen | `MULTI_INST=1` | `MULTI_INST=40` | 默认关；可选 WOTS `len` 批开关（已验证非默认） |
| Sign | 同上 | 同上 | FORS/WOTS 批开关默认 **OFF**（最优=标量 OneShot） |
| Verify | 同上 | 同上 | 同 Sign |

正确性门禁（每个算子）：

1. CPU `MULTI_INST=1` vs liboqs  
2. CPU `MULTI_INST=2`（验多实例 I/O 槽）  
3. SIM `MULTI_INST=1`（Sign SIM 预算极大 → **可门禁放宽为 CPU+NPU**，STATUS 写明）  
4. NPU `MULTI_INST=1` 正确性 + lean ΣTD  
5. NPU `MULTI_INST=40` 正确性 + lean ΣTD + η

### 波次 2 — SHA2-128f/s · 同上三算子 ✅（2026-10-11 · stamp `slhdsa_sha2_aiv_fullchip_20261011T070303Z` · 12/12）

源：`probe-f205-slhdsa-sha2-device` → incubating/stable `sha2/`。  
门禁：CPU MI∈{1,2} 12/12 · NPU MI=1 6/6 · fullchip N∈{1,40} 12/12 · 进 `pqc_operators_perf_910B3.md` §8。  
HashF Bridge（附录）：vs liboqs 36/36 + NPU lean 已有。

### 波次 3 — 扩参 192/256 s/f ✅（进行中 · 2026-10-11）

SHAKE 探针已扩六参数（可变 `n` + GM 流式 Sign/Verify）；SHA2 探针本已六参数。  
stable/incubating：`2 族 × 6 参数 × 3 算子 = 36` 目录已落树。

---

## 3. 性能矩阵（要采的表）

### 3.1 端到端（进 `qa/pqc_operators_perf_910B3.md` 新 §）

| 参数 | 算子 | N=1 ΣTD | N=40 ΣTD | η | 满核 op/s |
|------|------|--------:|---------:|--:|----------:|
| shake-128f | KeyGen/Sign/Verify | … | … | … | … |
| shake-128s | … | | | | |
| sha2-128f/s | … | | | | |

脚本（新建，抄 `mldsa_aiv_fullchip_taskdur.sh`）：

- `scripts/hidevlab/slhdsa_aiv_lean_taskdur.sh` — 单核矩阵（已有 shake lean 可扩）  
- `scripts/hidevlab/slhdsa_aiv_fullchip_taskdur.sh` — `NS_AIV="1 40"`

### 3.2 Hash 砖（不进端到端主表，进附录 / 专文）

| 族 | 模式 | batch | N=1 ΣTD | （可选）N=40 每核 batch=35 |
|----|------|------:|--------:|---------------------------:|
| SHAKE Bridge | OneShot | 1 / 35 | 已有 SIM ticks；补 NPU | 可选 |
| SHA2 HashF | OneShot | 1 / 35 | **已有** NPU lean 12/12 | 可选满核 |

说明：Hash 砖满核 = 40 个 AIV 各跑一批 HashF，测的是 **多流复制**，不是把 35 条拆核。

---

## 4. 落地步骤（可执行顺序）

1. **钉范围**：用户确认波次 1 是否 = SHAKE-128f/s × {KG,Sign,Ver}（推荐），是否同波带 HashF stable。  
2. **写 customspec 骨架** + `docs/specs/fips205-slhdsa-*-baseline-registry.md`。  
3. **vendor 探针 → incubating `exp-*`（薄）**：加 `MULTI_INST` Host/入口（抄 ML-DSA）；I/O 每实例独立 GM 槽。  
4. **门禁**：CPU×{1,2} + NPU×{1} vs liboqs。  
5. **复制 → `stable-*`**，改 STATUS/INDEX；incubating 可标「薄晋级源」。  
6. **采性能**：lean N=1 → fullchip N=40 → 写入 `pqc_operators_perf_910B3.md`。  
7. **波次 2**：SHA2 同样路径（先补 device NPU 单核正确性）。  
8. 授权后再 commit/push。

---

## 5. 风险与缺口（开工前知晓）

| 项 | 现状 | 处置 |
|----|------|------|
| Sign SIM 极慢 | SHAKE verify SIM 已数小时级 | stable 门禁以 **CPU+NPU** 为准；SIM 只抽 WOTS/Verify 或抽 128f |
| SHA2 device NPU | **已采** stamp `slhdsa_sha2_aiv_fullchip_20261011T070303Z` | 见 §8 / 满核矩阵 |
| 核内 batch 默认 | SHAKE E5 批开关默认 OFF（更快） | stable **默认关**；Batch 性能另行列「可选开关」 |
| UB/GM 多实例 | ML-DSA 踩过 `__gm__` 标量写坑 | 抄 DataCopy 整包写；`MULTI_INST=2` CPU 必测 |
| 参数爆炸 | 6 组 × 2 族 × 3 算子 = 36 目录 | 必须分波；先 128 |
| HiDevLab | 910B4；满核 N 以卡上 AIV 数为准（脚本默认 40） | `FULLCHIP_N` 可覆盖 |

---

## 6. 建议默认决策（请用户一句确认）

1. **先做 SHAKE-128f + 128s** 的 KeyGen / Sign / Verify stable（AIV-only）。  
2. **Batch**：端到端表只报单签名；HashF/WOTS 批另表；核内批开关默认 OFF。  
3. **满核**：`MULTI_INST=40`，与 ML-DSA AIV 同语义。  
4. **晋级**：同日薄 `exp-*` → `stable-*`（不改 AGENTS，除非另授权）。  
5. SHA2 端到端作波次 2；HashF Bridge 可插在波次 1 末作附录性能。

确认后按 §4 从步骤 2 开工。
