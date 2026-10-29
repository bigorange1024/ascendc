# Encrypt × cann-ntt · 专属知识库

> **核心问题**：ML-KEM-1024 Encrypt/Encaps 在 **迁入 cann-ntt NTT + 少 Host launch** 下正确且不卡死。  
> **维护**：主控；每刀短更新；失败优先；无杂讯。  
> **读者**：主控 + **subagent（只读）**。  
> **配套**：[能力清单](Encrypt-cann-ntt-capability-inventory.md) · [工作模式](Encrypt-cann-ntt-workmode.md) · [DAG](../rg-encrypt-cann-ntt.yaml)（**2026-09-14 机制图重做**：问题→事实→推论→决策；非战役台账） · 试验场 [`graph-tests/enc_cann_ntt/`](../../graph-tests/enc_cann_ntt/)

---

## 0. 锁定结论

### 0.1 路线底座（2026-09-08）

| ID | 事实 |
|----|------|
| L1 | 路线 = Host 编排 + **把 cann-ntt 有用代码迁入工程** 做 NTT/INTT（非外部 ACLNN 黑盒依赖）。 |
| L2 | 参数 = **1024 / k=4**。 |
| L3 | 早期主目标 = **不卡死**；现已叠加 **liboqs 正确性 + 1 Host launch**。 |
| L4 | 落点 = `graph-tests/enc_cann_ntt/`。 |
| L5 | 主控不写核；subagent 编码；实验设计用 `thirdparty/cannbot-skills`。 |
| L6 | 禁抄 PKE/KEM 算子级实现；准全链探针可参考契约、禁抄码（NTT 已换）。 |

### 0.2 ★固定交付形态（2026-09-13）

| ID | 事实 |
|----|------|
| L7 | **Encrypt 交付** = `EN16-encrypt-1launch`（Host launch=1；设备 DecodeEk+Encrypt）。 |
| L8 | **Encaps 交付** = `EP07-encaps-1launch`（Host launch=1；设备 FO+Decode+Encrypt）。 |
| L9 | I/O：Encrypt `ek_pke\|m\|r`+LUT→`c`；Encaps `ek_kem\|m`+LUT→`c\|K`；禁 Host 中间态输入。 |
| L10 | 命名：随机性 FIPS **`r`**（禁生产路径 `coins`）。 |
| L11 | NPU×30：Encrypt/Encaps hang=0；Ops12（2026-09-14）Σ Task Duration：**Encrypt=577.320 µs**、**Encaps=605.540 µs**（现行表见 `qa/pqc_operators_perf_910B3.md`；旧台账已归档）。 |
| L12 | 并列版本：**AIV NTT** = `AE-E` / `AE-P`（互不抄核）；见 `Encrypt-aiv-vector-kb.md`。 |
| L13 | EN15/EP06（launch=2）保留为**历史对照**，非交付终点。 |
| L14 | 相对排序：cann 上 **Encaps < KEM KeyGen**（605 < 683）；因 KeyGen≈Encrypt，KEM 尾部（H(ek)+拼 dk）重于 FO。对照 aiv 线 Encaps≫KeyGen（Encrypt 族更贵）。 |

---

## 1. 架构不变量（算法 / 工程）

| ID | 不变量 | 含义 |
|----|--------|------|
| A1 | **交付核** = 单 MIX `enc_fused_1`：Phase0(AIV)→SyncAll→L2(MIX) | 积木期曾用多段 Host launch；交付已融为 1 launch |
| A2 | Prep / 采样默认 AIV；Cube 段沿用 L2 flag{1,2,3} | 避免 AIC 空等 AIV 大体量（旧卡死画像） |
| A3 | 禁止自研 Encrypt GATE **4/8** 与 Cube 二段复用同核 | 旧 hang 线已证明该拓扑高风险 |
| A4 | NTT I/O 以 **迁入 cann-ntt 布局** 为准 | 旧 Tag5T/UB 融合布局不默认兼容 |
| A5 | `n=256,q=3329`；BAT **2-digit**（KEM 路径） | 与 OpenI cann-ntt ML-KEM 验收档一致 |
| A6 | 一刀一目录；有同步则跑 cannbot **sync_audit** | 红线禁否决 |
| A7 | `SyncAll` 仅顶层段边界；禁 SoftSync / flag 5/7 | D09 / 工程 KB |

---

## 2. 从旧 hang 线继承的禁令（只读继承 · 勿复验当新发现）

来源：`Encrypt-hang-rewrite-kb.md`（摘要）：

| ID | 禁令 |
|----|------|
| B1 | INTT 换 CrossCore flag **5/7** → 永禁 |
| B2 | AIC 仍在 CrossCore Wait 时 `SyncAll` → 永禁 |
| B3 | 自造 AIC↔AIV SoftSync / 乱 recreate stream → 永禁 |
| B4 | 照抄现有 Encrypt 核 → 永禁 |
| B5 | 仅加 Host launch / 假 UB 循环 / 同质 SIM 体量加压当「已解卡死」→ 不充分 |
| B6 | CPU 绿不作卡死因果证据 |
| B7 | sync_audit 红线不可主观否决（ER02/X25） |

---

## 3. cann-ntt 迁入要点（工程）

| ID | 知识点 |
|----|--------|
| C1 | OpenI 树：`thirdparty/cann-ntt/`；内核 MIX `CubeNtt`；KEM：N=256、q=3329、2-digit BAT。 |
| C2 | 作者 `merged_dsa` 包：同族矩阵化 NTT；`ntt_vec.hpp`=digit-split/Barrett **不是** butterfly NTT。 |
| C3 | 本线不依赖「小 N 走纯 AIV」口述；以仓库实码为准。 |
| C4 | 迁入范围（预期）：设备 split/mmad/merge、tiling、host launch 壳、KEM 矩阵生成脚本；**不迁** ACLNN 注册全栈（除非单刀子项证明需要）。 |
| C5 | 迁入后第一刀应 **单独** 跑通 NTT（及可选 INTT），再挂 Encrypt 编排。 |

---

## 4. 算法能力锚点（详见能力清单）

Encrypt 需要且仓内已有（禁算子级抄码）：SHAKE/Keccak、SampleNTT、CBD η₂、MultiplyNTTs/内积、ByteEncode/Decode、Compress/Decompress、mod_q。  
**缺口（积木期）**：工程内可 launch 的 cann-ntt NTT；Host 多段 Encrypt 壳；Matvec↔新 NTT 布局对齐 — **已由 EN01–EN16 闭合**。

---

## 5. 实验台账（本线）

| 刀 | 目录 | 结果 | 沉淀 |
|----|------|------|------|
| EN01 | `EN01-kem256-ntt-port/` | **PASS-NOHANG** | X30；N0 |
| EN02 | `EN02-ntt-intt-2launch/` | **PASS-NOHANG** | X31；INTT+双 launch |
| EN10 | NPU 真机跑 EN09 链 | **PASS-NOHANG**；910B3；全段 golden match | X39 |
| EN11 | NPU 连续多轮 EN09 | **PASS-NOHANG**；EN11e R=200 soft=0 hang=0 | S11；X40 |
| EN12 | NPU sticky SampleNTT | **PASS-NOHANG**；R=32/64 | S12；X41 |
| EN15 | `EN15-encrypt-2launch/` | **PASS** SIM launch=2 | 历史对照 |
| EP06 | `EP06-encaps-2launch/` | **PASS** SIM launch=2 | 历史对照 |
| **EN16** | `EN16-encrypt-1launch/` | **★固定** SIM+NPU×30；ΣTD=**577.320 µs**（2026-09-14） | S13；L7 |
| **EP07** | `EP07-encaps-1launch/` | **★固定** SIM+NPU×30；ΣTD=**605.540 µs**（2026-09-14） | S14；L8 |

### 失败（优先）

| ID | 结论 | 含义 |
|----|------|------|
| （空） | 本线尚无导致挂死的失败项 | — |

### 成功 / 教训

| ID | 结论 | 含义 |
|----|------|------|
| S0–S12 | 积木 EN01–EN12 台账（详见 git 历史本文件旧版） | Host 编排 + SampleNTT 贯通不挂 |
| S13 | EN16 1-launch：SIM c≡liboqs；NPU×30 hang=0；E2E≈573.8 µs | **★Encrypt 固定交付** |
| S14 | EP07 1-launch：设备 FO；SIM c/K≡liboqs；NPU×30 hang=0；E2E≈606.3 µs | **★Encaps 固定交付** |
| X39 | 真机 MagicDNS `cannlab-npu`；SOCKS；ASCEND_DEVICE_ID 选卡；SOC=Ascend910B3 | 勿写死旧 IP |
| X40 | `LD_LIBRARY_PATH=out/lib`；`verify_result.py`；禁盲目 `pkill -f` | 远程循环先落地再 nohup |
| X41 | Host `aclrtSetDevice` 必须逻辑 **0** | sticky 勿误读 env |
| X42 | lean msprof = 轻量 profiling；e2e=Σ Task Duration（非 Lean 定理证明器） | 报告口径 |
| X43 | 1launch 融核无法拆 NTT vs SHA3；旁证 2launch prep≈306.5 / compute≈233.9 → ≈1:1.31 | 细拆另开 brick msprof |

---

## 6. TRACE（上机时）

100–199 Host / 200–299 AIV0 / 300–399 AIV1 / 400–499 AIC / 900+ 异常。

---

## 7. 推理图

- DAG：`docs/rg-encrypt-cann-ntt.yaml`
- 工具：`rg_validate.py --yaml …` · `rg_audit.py` · `rg_render.py`；兼容 `scripts/check_rg_dag.py`
- 试验场 INDEX：`graph-tests/enc_cann_ntt/INDEX.md`
- 1-launch 战役：`graph-tests/enc_cann_ntt/encrypt-encaps-1launch-sim/`
