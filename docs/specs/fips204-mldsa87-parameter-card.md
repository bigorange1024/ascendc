# FIPS 204 ML-DSA-87 参数卡（实验开局 · 未锁生产）

**状态**：**实验草案**（2026-09-25；**2026-09-29** 增补 Verify_internal 探针）— 用于 `formal-method` 检验；**未**经用户锁生产决议  
**现行 CT**：`T-MLDSA-87-VERIFY`（Verify_internal · aiv-ntt · 探针）；Sign/KeyGen CT 已收束（`next=Stop`）  
**标准**：FIPS 204（ML-DSA）；参数组 **ML-DSA-87**（历史称 Dilithium5）  
**禁令**：禁零垫凑 \((k,\ell)\)；禁把 ML-KEM \(q=3329\) / Ops12 当本参数组算术；禁 Host 冒充设备 FO/SHAKE 主路径；**禁 Alg.2/`ctx` 与 Alg.3 拼接入 AIV 主路径**

**闭包表**：[`docs/specs/closure-tables/T-MLDSA-87-VERIFY.yaml`](closure-tables/T-MLDSA-87-VERIFY.yaml)（**现行**）· [`T-MLDSA-87-SIGN.yaml`](closure-tables/T-MLDSA-87-SIGN.yaml)（Sign 审计）· [`T-MLDSA-87-KEYGEN.yaml`](closure-tables/T-MLDSA-87-KEYGEN.yaml)（KeyGen 审计）  
**边界/方案**：Verify [`docs/notes/F204-ML-DSA-87-Verify_internal-边界与查缺.md`](../notes/F204-ML-DSA-87-Verify_internal-边界与查缺.md) · Sign [`docs/notes/F204-ML-DSA-Sign_internal-边界与业界实践.md`](../notes/F204-ML-DSA-Sign_internal-边界与业界实践.md)  
**Skill**：`.cursor/skills/formal-method/`

---

## 0. 实验范围

| 项 | KeyGen（已收束） | Sign（已收束） | Verify（**现行探针**） |
|----|------------------|----------------|------------------------|
| 参数组 | **仅 ML-DSA-87** | 同左 | 同左 |
| 算子 | KeyGen_internal | Sign_internal（Alg.7） | Verify_internal（Alg.8） |
| 外层 | — | Alg.2 @ Host | Alg.3 @ Host |
| 验收 | probe CPU+SIM+NPU | 同左 | Host 齐；**Device 待开**；未达前 `PermitCode=DENIED` |
| AI Core | **aiv-ntt** | **aiv-ntt** | **aiv-ntt**（单 AIV） |
| golden | ACVP KeyGen | ACVP SigGen | ACVP SigVer internal |

停问点：参数表数字若与你持有的 FIPS 204 文本不一致，**先改本卡**再继续 Probe。
---

## 1. 公共参数（全 ML-DSA 组）

| 符号 | 值 | 备注 |
|------|-----|------|
| \(n\) | 256 | 多项式次数 |
| \(q\) | **8380417** | 素数；**≠** ML-KEM 3329 |
| \(d\) | 13 | Power2Round |

---

## 2. ML-DSA-87 专用（FIPS 204 Table）

| 符号 | 值 | 备注 |
|------|-----|------|
| \((k,\ell)\) | **(8, 7)** | 真参数；**禁零垫** |
| \(\eta\) | 2 | 秘密多项式界 |
| \(\tau\) | 60 | SampleInBall 汉明重量 |
| \(\beta\) | \(\tau\cdot\eta=120\) | |
| \(\gamma_1\) | \(2^{19}\) | |
| \(\gamma_2\) | \((q-1)/32=261888\) | |
| \(\omega\) | 75 | hint 重量上界 |
| 安全类别 | 5（约） | 以 FIPS 204 正文为准 |

---

## 3. 算子依赖直觉（须落图谱 id，见 CT）

### 3.1 KeyGen（已登记）

1. 参数卡 · \(\mathbb{Z}_q\) · NTT/INTT · SHAKE · ExpandS · pk/sk pack · KeyGen 顶层  

### 3.2 Sign_internal（现行）

1. 复用：参数卡 · \(\mathbb{Z}_q\) · aiv-ntt · skDecode · SHAKE  
2. **新开**：ExpandA · ExpandMask · SampleInBall · Decompose/HighBits/LowBits/MakeHint · sig/w1 pack · Sign_internal 顶层  
3. **不做进核**：Alg.2 `ctx→M'`、核上采 `rnd`  

可挂靠已证 \(\Gamma\)（方法论，**不**等于 DSA 算术已覆盖）：`C-SHAKE-XOF`、`C-KECCAK-F1600`、`C-BUILD-MODE`、`C-ACL-SESSION`、eng-anti-hang / `C-FAIL-FALSE-GREEN`、`C-PERF-CALIBER-SIGMA-US`、Forbidden `X-NO-*`。

---

## 4. I/O 草图

### 4.1 KeyGen_internal

| 项 | 草案 |
|----|------|
| 输入 | ξ（32B seed） |
| 输出 | `pk`（2592B）、`sk`（4896B） |
| 对拍 | ACVP ML-DSA-87 KeyGen / liboqs |

### 4.2 Sign_internal（设备契约）

| 项 | 草案 |
|----|------|
| 输入 | `sk`（4896B）、`M'`（字节串；Host 已做 Alg.2 编码）、`rnd`（32B）、`mlen` |
| 输出 | `σ`（4627B）= `c̃`(64) ‖ `z`(7×640) ‖ `h`(ω+k=83) |
| 对拍 | ACVP SigGen（固定 rnd）/ liboqs `signature_internal` |
| Host 外壳 | `rnd`←RBG\|0³²；`M'←0x00‖|ctx|‖ctx‖M`；再调设备 |

`contract_declared`：本卡 + Sign CT 已声明上述草图 → `contract_declared: true`；**精接口仍须 customspec** 后方可 Write `examples/`。

---

## 5. 修订记录

| 日期 | 变更 |
|------|------|
| 2026-09-25 | 初稿：formal-method 实验 Expand / Probe 队首 |
| 2026-09-25 | SAMPLE：ExpandS η=2 Host 探针 `probe-f204-aiv-ntt-sample-keygen`（route=aiv-ntt） |
| 2026-09-25 | PACK + Host KEYGEN：ACVP ML-DSA-87×25；`M_probe=∅`；设备 SIM 另开 |
| 2026-09-28 | 拍板 NPU=`Sign_internal`；增补 §0/§3.2/§4.2；现行 CT→SIGN |