# PENDING_CERT — Γ 确认记录

**政策**：`tests_ok: true` 的 `candidate` 须你确认后，Agent 才可改为 `certified` + `gamma: true` + `user_certified: true`。

## 2026-09-23 确认结果

- **用户确认**：`确认`（视为 PENDING_CERT **全部**升 Γ）
- **本轮升 certified**：88
- **仍 candidate**（`tests_ok: false`，未升）：3  
  - `C-CBOT-ASCENDC_SYNC_AUDIT`  
  - `C-CBOT-ASCENDC_API_BEST_PRACTICES`  
  - `C-CBOT-ASCENDC_CRASH_DEBUG`  
  （本机缺 `thirdparty/cannbot-skills`）
- **forbidden**：5（未改 status）  
  - `X-NO-NTT-MATMUL`, `X-NO-FROZEN-COPY`, `X-NO-ZERO-PAD-K`, `X-NO-HOST-FO`, `X-NO-L18-BLIND-EDIT`
- **已 certified / γ**：88
- **节点总数**：96（当时）

确认话术示例（后续增量）：`确认 PENDING_CERT 全部 certified` 或 `确认 certified: C-xxx,C-yyy`。

## 2026-09-25 · ML-DSA-87 KeyGen 实验（formal-method 检验）

**\(\Gamma\) 策略**：`gamma_policy=retrospective`（用户 2026-09-25）—  
**先不升 certified**；按 `tests_ok` 推论继续 Probe。实验**成功**再批量追溯；**失败/中止则不升 cert**。  
**路线**：本 T **仅 aiv-ntt**（用户 2026-09-25；cube 旁路）。  
下列为审计清单，**勿催确认**。

| ID | tests_ok | 说明 |
|----|----------|------|
| `C-DSA87-PARAM-CARD` | true | 参数卡；延后追溯 |
| `C-DSA-MOD-Q` | true | Host 探针 PASS；延后追溯；设备向量另开 |
| `C-DSA-AIV-NTT` | **true** | 本 T 唯一 NTT 路线；自包含 CPU+SIM PASS |
| `C-DSA-CUBE-NTT` | true | 已抽离；**本 T 不接入** |
| `C-DSA-NTT` | **true** | 契约层；deps=`C-DSA-AIV-NTT` only |
| `C-DSA-SAMPLE-KEYGEN` | **true** | Host ExpandS η=2；探针 `probe-f204-aiv-ntt-sample-keygen`；延后追溯 |
| `C-DSA-PACK-KEY` | **true** | Host pk/sk pack；`probe-f204-aiv-ntt-pack-key`；延后追溯 |
| `C-DSA87-KEYGEN` | **true** | Host ACVP×25 + 设备 Gather SIM + **stable MULTI_INST NPU mi=1/40**（pk DataCopy · 2026-09-30）；**+sk/ok 同族** Local+DataCopy（SIM 2026-10-02 · `D-HOST-GM-LOCAL-DATACOPY`） |

仍 candidate（旧）：3 个 cannbot。  
CT：`T-MLDSA-87-KEYGEN.yaml`（`permit=DENIED`，`route=aiv-ntt`，`M_probe=∅`，`next=Stop`）。  
设备整包 KeyGen/SIM：**Gather aiv-ntt 已嵌**（`probe-f204-aiv-ntt-keygen-device`）。

收工成功时追溯话术（现在不用）：  
`确认 certified: C-DSA87-PARAM-CARD,C-DSA-MOD-Q,…（本 T 相关 tests_ok 全集）`

## 2026-09-28 · ML-DSA-87 Sign_internal（历史登记 · 已被 09-29 收束覆盖）

**拍板**：NPU = FIPS 204 **Alg.7 `Sign_internal`**；Host = Alg.2（`ctx→M'` + `rnd`）。  
**CT（当时）**：`permit=DENIED`，曾 `next=Certify-prep`；后经 S4+/arith-vec → 见下节 **Stop**。
**\(\Gamma\) 策略**：继续 `retrospective`（不催升）。  
**方案**：[`docs/notes/F204-ML-DSA-87-Sign_internal-aiv-ntt实现方案.md`](../../notes/F204-ML-DSA-87-Sign_internal-aiv-ntt实现方案.md)

| ID | tests_ok | 说明 |
|----|----------|------|
| `C-DSA-SIGN-BOUNDARY` | **true** | 边界决策笔记齐；延后追溯 |
| `C-DSA-ROUNDING` | **true** | Host PASS；`probe-f204-aiv-ntt-rounding`；延后追溯 |
| `C-DSA-PACK-SIG` | **true** | Host PASS；`probe-f204-aiv-ntt-pack-sig`；延后追溯 |
| `C-DSA-EXPAND-MASK` | **true** | Host PASS；`probe-f204-aiv-ntt-expand-mask`；延后追溯 |
| `C-DSA-SAMPLE-IN-BALL` | **true** | Host PASS；`probe-f204-aiv-ntt-sample-in-ball`；延后追溯 |
| `C-DSA-EXPAND-A` | **true** | Host PASS；`probe-f204-aiv-ntt-expand-a`；延后追溯 |
| `C-DSA87-SIGN-INTERNAL` | **true（Host+Device S4 正向 aiv）** | Host×30；Device `SIGN_NTT=aiv` CPU+SIM tg12 tick=**7446383**（S3=7717167）；INTT/点积仍标量；延后追溯 |

KeyGen 清单（上节）仍有效，可被 Sign CT `infer_from_tests_ok`。

## 2026-09-29 · arith-vec MicroFill（Wire V1 已齐 · 收束）

**图谱定调**：`docs/rg-mldsa87-sign-internal.yaml` → `D-REJECT-V2A` / `F-WIRE-V1-DONE`。  
**CT**：`T-MLDSA-87-SIGN.yaml` → `next=Stop` / `M_probe=[]`（tests_ok 齐；Γ retrospective **不催**）。  
**KB**：[`docs/notes/F204-ML-DSA-arith-vec-kb.md`](../../notes/F204-ML-DSA-arith-vec-kb.md)

| ID | tests_ok | 说明 |
|----|----------|------|
| `C-DSA-ARITH-VEC` | **true**（MicroFill；Γ 仍 candidate） | W1–W5 微探针齐；Wire V1；Wire V2 Sign INTT-exit fuse（6550017）；RoundTrip/KeyGen-P2R-fuse REJECT；retrospective **不催**升 Γ |

S4+ Sign/KeyGen 证据保留；本波 **不**催升主链 Γ。嵌 W4/W5 入 Sign ≠ Missing，须另开 Probe。

## 2026-09-30 · ML-DSA-65 Verify_internal（Archive · retrospective）

**CT**：`T-MLDSA-65-VERIFY.yaml`（`permit=DENIED`，`next=Stop`，`M_probe=[]`，`minimal_fill_head=null`）。  
**\(\Gamma\) 策略**：继续 `retrospective`（**不催**升）。  
**积木**：C-DSA65-{EXPAND-A,SAMPLE-IN-BALL,PACK-SIG,PACK-KEY,PARAM-CARD} 由 Sign/KeyGen 推论；本刀顶层 Verify Host+Device 已绿。

| ID | tests_ok | 说明 |
|----|----------|------|
| `C-DSA65-VERIFY-INTERNAL` | **true** | Host ACVP tg10×15 + Device Gather CPU/SIM（accept tick **3433926** · reject **3123639**）；Γ candidate；retrospective **不催**升 Γ |

## 2026-09-30 · ML-DSA-44 Sign_internal（Stop · retrospective）

**CT**：`T-MLDSA-44-SIGN.yaml`（`permit=DENIED`，`next=Stop`，M_probe=∅ · Archive PASS）。  
**工作树**：`main` only。  
**\(\Gamma\) 策略**：`retrospective`（不催升）。  
**要点**：γ₁=2¹⁷ + γ₂=/88 **双叉**；禁挂靠 87/65。

| ID | tests_ok | 说明 |
|----|----------|------|
| `C-DSA44-ROUNDING` | **true** | Host PASS · γ₂=95232 |
| `C-DSA44-PACK-SIG` | **true** | Host PASS · σ=2420 |
| `C-DSA44-EXPAND-MASK` | **true** | Host PASS · γ₁=2¹⁷ · ℓ=4 |
| `C-DSA44-SAMPLE-IN-BALL` | **true** | Host PASS · τ=39 · ĉ=32 |
| `C-DSA44-EXPAND-A` | **true** | Host PASS · (4,4) |
| `C-DSA44-SIGN-INTERNAL` | **true** | Host ACVP×30 + Device SIM tick **6732003**；Γ candidate 不催 |

## 2026-09-30 · ML-DSA-44 Verify_internal（Stop · retrospective）

**CT**：`T-MLDSA-44-VERIFY.yaml`（`permit=DENIED`，`next=Stop`，M_probe=∅）。  
**工作树**：`main` only。  
**\(\Gamma\) 策略**：`retrospective`（不催升）。  
**要点**：γ 双叉积木挂靠 44-Sign；禁挂靠 `C-DSA-ROUNDING`；Host+Device 齐。

| ID | tests_ok | 说明 |
|----|----------|------|
| `C-DSA44-VERIFY-INTERNAL` | **true** | Host ACVP tg8×15 + Device E2 Gather CPU/SIM（accept tick **2102017** · reject **2320635**）；Γ candidate 不催 |

## 本轮已升 Γ 波次摘要（2026-09-23）

| 波次 | 数量 |
|------|------|
| W0 | 1 |
| W1 | 16 |
| W2 | 37 |
| W3 | 8 |
| W4 | 11 |
| W5 | 1（`C-FAIL-FALSE-GREEN`；X-NO-* 保持 forbidden） |
| W6 | 4 |
| W7 | 10（不含 3 个 cannbot candidate） |

## 2026-10-02 · ML-DSA cube-ntt KeyGen 波（Expand · retrospective）

**CT**：`T-MLDSA-CUBE-KEYGEN-WAVE.yaml`（`permit=DENIED`；`missing=[]`；KeyGen 44/65/87 + INTT `tests_ok=true`；`next=Stop`）。
**驻留**：KEM 式 1 MIX=1 用例；禁双主人共享；禁生产 aiv-ntt。
**算子序**：KeyGen(44→65→87)；Sign/Verify 后序。
**Γ**：retrospective（不催升）。

| ID | tests_ok | 说明 |
|----|----------|------|
| `C-DSA-CUBE-NTT` | true | 既有 fwd 探针 |
| `C-DSA-CUBE-INTT` | **true** | `probe-f204-cube-intt-author` CPU+SIM PASS · tick **32225**（2026-10-02）；Γ candidate 不催 |
| `C-DSA44-KEYGEN-CUBE` | **true** | `probe-f204-cube-keygen-device-44` 1-launch MIX · CPU+SIM ACVP · tick **1929816**（2026-10-03） |
| `C-DSA65-KEYGEN-CUBE` | **true** | `probe-f204-cube-keygen-device-65` · tick **3045077**（2026-10-03） |
| `C-DSA87-KEYGEN-CUBE` | **true** | `probe-f204-cube-keygen-device-87` · tick **4796382**（2026-10-03） |

## 2026-10-04 · ML-DSA cube-ntt Sign 波（Stop · retrospective）

**CT**：`T-MLDSA-CUBE-SIGN-WAVE.yaml`（`permit=DENIED`；`next=Stop`）。  
**驻留**：1 MIX=1 用例；拒采环满 6 墙；禁跳墙（REJECT）。  
**Γ**：retrospective（不催升）。

| ID | tests_ok | 说明 |
|----|----------|------|
| `C-DSA44-SIGN-CUBE` | **true** | CPU+SIM ACVP · tick **7468511** |
| `C-DSA65-SIGN-CUBE` | **true** | CPU+SIM ACVP · tick **4187034** · sk 分墙 |
| `C-DSA87-SIGN-CUBE` | **true** | CPU+SIM ACVP · tick **5013436** |

## 2026-10-05 · ML-DSA cube-ntt Verify 波（Stop · retrospective）

**CT**：`T-MLDSA-CUBE-VERIFY-WAVE.yaml`（`missing=[]`；`permit=DENIED`；`next=Stop`）。  
**驻留**：1 MIX=1 用例；4 Cube 墙；Host `A_expand.bin`；44 UseHint /88 · 65/87 /32。  
**Γ**：retrospective（不催升）。  
**对照**：见 `docs/notes/F204-ML-DSA-cube-vs-aiv-SIM-tick对照.md`。

| ID | tests_ok | 说明 |
|----|----------|------|
| `C-DSA44-VERIFY-CUBE` | **true** | accept tick **2106910** · reject **2329598** |
| `C-DSA65-VERIFY-CUBE` | **true** | accept tick **2897088** · reject **2530317**（vs aiv −16%） |
| `C-DSA87-VERIFY-CUBE` | **true** | accept tick **3548417** · reject **3488891**（vs aiv −30%） |

---

## 2026-10-05 · cube 战役追溯升 Γ · **用户确认**

**用户**：`确认 cube 批次升 Γ`（同日）；授权按参数组拆 3 张 incubating Write CT；一算子一份 customspec；先文档后代码；验收仅 CPU/SIM；**禁分叉 / 禁自行推送**。

### 本轮升 certified（Agent 已执行）

**A. cube 批次（话术 10 id + 原语 NTT）**

| ID | 原 status |
|----|-----------|
| `C-DSA-CUBE-NTT` | candidate（Write Dep* 必依；与 INTT 同批） |
| `C-DSA-CUBE-INTT` | candidate |
| `C-DSA{44,65,87}-KEYGEN-CUBE` | candidate |
| `C-DSA{44,65,87}-SIGN-CUBE` | candidate |
| `C-DSA{44,65,87}-VERIFY-CUBE` | candidate |

**B. 闭合 Write \(M_{\mathrm{cert}}\) 的 Dep\* 积木（均已 `tests_ok`）**

`C-DSA-MOD-Q` · `C-DSA-PACK-KEY` · `C-DSA-SAMPLE-KEYGEN` · `C-DSA-SIGN-BOUNDARY` · `C-DSA-VERIFY-BOUNDARY` · `C-DSA44-{PARAM-CARD,SAMPLE-KEYGEN,PACK-KEY,PACK-SIG,EXPAND-A,EXPAND-MASK,SAMPLE-IN-BALL,ROUNDING}` · `C-DSA65-{PARAM-CARD,SAMPLE-KEYGEN,PACK-KEY}` · `C-DSA87-PARAM-CARD`

**未升**：aiv-ntt 顶层 INTERNAL 交付节点、cannbot candidate、forbidden。

**处置**：`status=certified` · `gamma=true` · `user_certified=true`。  
**下一步**：`T-MLDSA-CUBE-{44,65,87}-INCUBATING` Write · customspec 齐后再「可以写代码」。

## 2026-10-06 · SLH-DSA-SHAKE-128 Host/AscendC 冷启动（retrospective · 勿催确认）

**CT**：`T-SLHDSA-SHAKE-128-HOST` · AscendC KeyGen/Sign/Verify CPU + WOTS SIM PASS · `next=Stop` · `permit=DENIED`  
**\(\Gamma\) 策略**：`retrospective` — **先不升 certified**；成功后再批量追溯。

| ID | tests_ok | 说明 |
|----|----------|------|
| `C-SLHDSA-SHAKE128-PARAM-CARD` | true | 参数卡 + 尺寸交叉；延后追溯 |
| `C-SLHDSA-SHAKE128S-HOST` | true | liboqs Host smoke · AscendC Sign/Verify CPU · σ=7856 |
| `C-SLHDSA-SHAKE128F-HOST` | true | liboqs Host smoke · AscendC Sign/Verify CPU · σ=17088 |

收工成功时追溯话术（现在不用）：  
`确认 certified: C-SLHDSA-SHAKE128-PARAM-CARD,C-SLHDSA-SHAKE128S-HOST,C-SLHDSA-SHAKE128F-HOST`

## 2026-10-08 · SLH-DSA-SHAKE 批哈希向量化（retrospective · 勿催确认）

**CT**：`T-SLHDSA-SHAKE-VEC` · Probe · `next=Probe` · 队首 `C-SLHDSA-SIGN-VEC-SIM` · `permit=DENIED`  
**\(\Gamma\) 策略**：`retrospective` — **先不升 certified**；SIM 实验成功后再议追溯。

| ID | tests_ok | 说明 |
|----|----------|------|
| `C-SLHDSA-SHAKE-SCALAR-DEVICE` | true | 标量 device 基线；延后追溯 |
| `C-SLHDSA-HASH-INDEP-SCHED` | true | 可批切面笔记+RG；延后追溯 |
| `C-SLHDSA-SHAKE-BATCH-BRIDGE` | true | E1 + 扫线 batch≤64 · ~1.77× vs 多次 b=1 |
| `C-SLHDSA-WOTS-BATCH-SIM` | true | E2/E3 · tick 3322365 vs 标量 3365080（+1.3%） |
| `C-SLHDSA-FORS-BATCH-SIM` | **true** | E4 · tick 430590 vs serial 512645（**+16%**） |
| `C-SLHDSA-SIGN-VEC-SIM` | **false** | **队首** E5：device FORS/WOTS 批已挂（CPU 绿）；待 Sign SIM |
| `X-NO-BATCH-SERIAL-HASH-CHAIN` | forbidden | 串行链假 batch |

