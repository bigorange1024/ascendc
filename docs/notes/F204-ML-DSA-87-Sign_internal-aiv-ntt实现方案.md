# F204 ML-DSA-87 · Sign_internal · aiv-ntt 实现方案

**日期**：2026-09-28  
**CT**：`T-MLDSA-87-SIGN` · `route=aiv-ntt` · `gamma_policy=retrospective`  
**边界知识**：[`F204-ML-DSA-Sign_internal-边界与业界实践.md`](F204-ML-DSA-Sign_internal-边界与业界实践.md)  
**参数卡**：[`docs/specs/fips204-mldsa87-parameter-card.md`](../specs/fips204-mldsa87-parameter-card.md)  
**禁落**：未 GRANTED 前禁止 `examples/`；本方案只授权 `fill_whitelist` 内 Probe。

---

## 0. 目标与非目标

| | 内容 |
|--|------|
| **目标** | 单 AIV · 1-launch · `Sign_internal(sk, M', rnd) → σ`；Host 对拍 ACVP/liboqs；设备先标量 bring-up，再嵌 `C-DSA-AIV-NTT` |
| **非目标** | Alg.2 上核；Verify；HashML-DSA；external-μ 设备 API；cube-ntt；满卡多实例；stable/`examples` 交付 |

验收阶梯（与 KeyGen 同构）：

```text
Host Sign_internal 正确性
  → Host 原语探针（ExpandMask / SampleInBall / Rounding / PackSig / ExpandA）
  → 设备标量 1-launch AIV（CPU+SIM）
  → 向量 aiv-ntt 替换 NTT/内积（压 tick）
  → （另 CT）Verify_internal
```

---

## 1. 能力闭包（Dep*）

### 1.1 可挂靠（已 `tests_ok`，仍 candidate / 追溯升 Γ）

| ID | 角色 |
|----|------|
| `C-DSA87-PARAM-CARD` | (k,ℓ)=(8,7) 等 |
| `C-DSA-MOD-Q` | q=8380417 |
| `C-DSA-AIV-NTT` / `C-DSA-NTT` | 单 poly NTT/INTT |
| `C-DSA-PACK-KEY` | skDecode |
| `C-SHAKE-XOF` / `C-KECCAK-F1600` | 域分离须按 DSA 重验 |
| `C-BUILD-MODE` / `C-ACL-SESSION` | 编译与会话 |
| `C-FAIL-FALSE-GREEN` / eng-anti-hang | 假绿/卡死纪律 |
| `C-DSA87-KEYGEN` | 产 sk / ACVP 交叉（golden 源） |
| `X-NO-NTT-MATMUL` | Forbidden |

### 1.2 本 CT 新开（candidate · 初值 `tests_ok=false`）

| ID | 覆盖 FIPS | 建议探针 |
|----|-----------|----------|
| `C-DSA-EXPAND-A` | Alg.32 ExpandA / Alg.30 RejNTTPoly | Host：ρ→Â 与 pqcrystals/liboqs 对拍 |
| `C-DSA-EXPAND-MASK` | Alg.34 ExpandMask | Host：ρ'',κ → y |
| `C-DSA-SAMPLE-IN-BALL` | Alg.29 SampleInBall | Host：c̃ → c（τ=60） |
| `C-DSA-ROUNDING` | Alg.36–38 Decompose/HighBits/LowBits；MakeHint | Host：定点 rounding + hint |
| `C-DSA-PACK-SIG` | Alg.26–28 sigEncode / w1Encode | Host：σ 往返 + w1 编码 |
| `C-DSA87-SIGN-INTERNAL` | Alg.7 顶层 | Host 整包 → 设备标量 → aiv-ntt |

`C-DSA-SIGN-BOUNDARY`（meta）：记录「NPU=Sign_internal、Host=Alg.2」决策；无单独探针，evidence 挂边界笔记。

### 1.3 Missing 队首策略（retrospective）

```text
M_probe 优先序：
  1. C-DSA-ROUNDING + C-DSA-PACK-SIG     # 无 XOF 依赖，易 Host 绿
  2. C-DSA-EXPAND-MASK + C-DSA-SAMPLE-IN-BALL
  3. C-DSA-EXPAND-A                        # 与 KeyGen 共享；可从 device KeyGen 抽 Host 孪生
  4. C-DSA87-SIGN-INTERNAL Host
  5. C-DSA87-SIGN-INTERNAL Device 标量
  6. （可选）嵌 Gather aiv-ntt 压 tick
```

---

## 2. I/O 契约（设备 · Sign_internal）

| 项 | 规格 |
|----|------|
| 输入 | `sk[4896]`，`M'[mlen]`（字节；Host 已含 `0x00‖|ctx|‖ctx‖M` 的字节像），`rnd[32]`，`mlen` |
| 输出 | `sig[4627]`（`CTILDEBYTES=64` + `ℓ·POLYZ=7·640` + `ω+k=83`） |
| 失败 | rejection 超实现上界 → 明确错误码；**禁**输出半成品当 PASS |
| Launch | **1-launch · AIV_ONLY · blockDim=1**（单实例 bring-up）；满卡另开 |
| 随机 | **不**在核上采 `rnd`；hedged/deterministic 由 Host 决定后传入 |

Host 包装（非设备交付物）：

```text
Sign(sk, M, ctx):
  assert |ctx|≤255
  rnd ← OS-RNG | 0³²
  M' ← 0x00 || |ctx| || ctx || M
  return Sign_internal(sk, M', rnd)   # → NPU
```

---

## 3. 分阶段实现

### P0 · Expand（本文件交付时完成）

- 边界笔记 + 本方案入库  
- `graph.yaml` 登记 §1.2 节点  
- CT `T-MLDSA-87-SIGN` · `permit=DENIED` · `next_action=Probe`  
- 参数卡增补 Sign I/O  
- **不写**设备核

### P1 · Host 原语探针（可并行）

| 探针目录（建议名） | 能力 | golden |
|-------------------|------|--------|
| `probe-f204-aiv-ntt-rounding` | `C-DSA-ROUNDING` | vendor `rounding.c` / 自写定点 |
| `probe-f204-aiv-ntt-pack-sig` | `C-DSA-PACK-SIG` | pqcrystals pack 往返 |
| `probe-f204-aiv-ntt-expand-mask` | `C-DSA-EXPAND-MASK` | SHAKE256 + BitUnpack γ₁ |
| `probe-f204-aiv-ntt-sample-in-ball` | `C-DSA-SAMPLE-IN-BALL` | Fisher-Yates τ=60 |
| `probe-f204-aiv-ntt-expand-a` | `C-DSA-EXPAND-A` | SHAKE128 RejNTTPoly 8×7 |

共享库落点：`library/shared/f204_{rounding,pack_sig,expand_mask,sample_in_ball,expand_a}/`。  
复用 KeyGen vendor（`probe-f204-aiv-ntt-keygen-host/vendor/`）作对照，**抽离后自包含**，禁运行时依赖 thirdparty。

### P2 · Host Sign_internal 整包

- 探针：`probe-f204-aiv-ntt-sign-host/`  
- 实现：`Sign_internal` Host 孪生（可先链 vendor `crypto_sign_signature_internal`，再替换为本仓 `f204_*`）  
- golden：**NIST ACVP ML-DSA SigGen**（ML-DSA-87；含 hedged/deterministic）；交叉 liboqs `OQS_SIG_ml_dsa_87`  
- 固定 `rnd` + 固定 `M'` 字节对拍（internal 接口）；外层 `ctx` 仅 Host 单测

### P3 · 设备标量 bring-up（对标 KeyGen device）

- 探针：`probe-f204-aiv-ntt-sign-device/`  
- 拓扑：**1-launch AIV_ONLY**；优先 **UB 驻留热路径**，Â 可能放 GM（8×7×256×4 ≈ 56 KiB，单 UB 吃紧时流式 ExpandA 行）  
- 实现：设备 SHAKE + **标量** NTT（与 KeyGen device 同风格）；rejection 循环在核内  
- 验收：CPU + SIM；ACVP 单向量（固定 rnd）字节一致；记 **Total tick**  
- 对照锚：KeyGen device SIM ≈ **4.85M** tick；Sign 期望因 rejection×~4 与更多哈希更高——先正确性后压

### P4 · 嵌 aiv-ntt（性能刀）

- 将 P3 标量 NTT/INTT / 点积替换为 `C-DSA-AIV-NTT` / `C-DSA-AIV-INTT` Gather 路径  
- 保持 1-launch、I/O 契约不变  
- **已完成（2026-09-28）**：fwd Gather + Gather-INTT（融 f）；SIM tick **6710050**（S3 7717167 → ≈−13%）  
- 残留：点积仍标量  
- **不**在本阶段引入多 AIV 分片 Sign（与「一核一实例」满卡模型正交）

### P5 · （另 CT）Verify_internal

- 复用 ExpandA、SampleInBall、Rounding(UseHint)、PackSig、NTT  
- 本方案只预留 deps，不排期写码

---

## 4. 内存与编排要点（aiv-ntt）

| 对象 | 量级 | 建议 |
|------|------|------|
| Â (NTT) | 56 KiB | GM 常驻或按行 Expand+用+弃 |
| s1/s2/t0 NTT | ~7+8+8 poly | 一次 NTT 后 UB/GM 缓存，跨 rejection 复用 |
| y, w, z, w1 | 每轮重建 | UB 流水；reject 后原地覆盖 |
| SHAKE 状态 | 小 | 与 KEM 相同 ProcessInline 纪律 |
| 输出 σ | 4627 B | 尾部 GM 写出 |

编排原则（继承 KeyGen / KEM aiv-ntt）：

1. **单 AIV 完整实例**（`GetBlockIdx` 预留多实例槽，bring-up 用 1）。  
2. **启动时输入齐**（sk/M'/rnd 已在 GM）；禁 Host 中途喂预计算。  
3. **rejection 不回 Host**（整环在核内）。  
4. CPU/SIM 分叉走 `ASCENDC_BUILD_*`；SIM 遵守单 session / `func_key` 约束。

---

## 5. 测试与假绿门禁

| 层 | 必须 |
|----|------|
| Host 原语 | 与 Python/vendor 逐系数或逐字节 |
| Host Sign | ACVP 向量集；确定性 `rnd=0` + 至少一组非零 rnd |
| Device | 同输入 → 与 Host 字节一致；SIM tick 入 STATUS |
| 假绿 | 拒绝「只比长度」「只跑 1 轮强制不 reject」当 PASS；超上界须可观测失败 |
| 性能 | 正确性 PASS 前不谈 NPU µs；口径对齐 `C-PERF-CALIBER-SIGMA-US` |

---

## 6. 与 KeyGen CT 的关系

| CT | 状态 |
|----|------|
| `T-MLDSA-87-KEYGEN` | Host 链完成 · `M_probe=∅` · `next=Stop`；设备标量可选证据已有 |
| `T-MLDSA-87-SIGN` | **现行焦点**（本方案）；`permit=DENIED` 直至 Missing 按队首消掉 |

KeyGen 的 Γ 仍 `retrospective`：Sign 实验可**推论依赖**其 `tests_ok`，不强制先升 certified。

---

## 7. 下一动作（自动机）

```text
Expand ✓（本文件 + CG 入库 + CT）
→ next_action = Probe
→ minimal_fill_head = C-DSA-ROUNDING   # 或与 PACK-SIG 并行 Host
```

写码许可：仅 `ascendc-tests/probe-f204-*` + `library/shared/f204_*` + 本文档/CT/图谱；**DENIED ⇒ 禁 examples/**。
