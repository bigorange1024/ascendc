# F204 ML-DSA · 对照 ML-KEM 的向量/标量改造与实验计划

**日期**：2026-09-29  
**范围**：已交付设备算子 `KeyGen_internal` / `Sign_internal`（Gather NTT/INTT 已嵌）  
**方法**：先抄 F203 AscendC 选型原则，再 DSA 落点；**SIM A/B 决胜负**，禁止「能向量就默认上」。

---

## 0. 从 ML-KEM 抄来的原则

| 原则 | F203 证据 | 对 F204 的含义 |
|------|-----------|----------------|
| **类 A：per-lane 算术** → 默认可向量 | Compress/Decompress `*_D_VEC=1` | Reduce32 / Caddq / Power2Round / Decompose / 点积（数学上）属此类 |
| **类 B：跨字节 bit 重组** → 默认标量组循环 | ByteEncode d=5/11：VEC=2 **+7%~+12% tick 不采纳** | η/t0/t1/z/w1/hint pack-unpack **先保持标量**；可选对照实验 |
| **SHA3/SHAKE** → **本波不作为向量主攻** | 设备 Keccak 仍标量后端；R4 微优 e2e 持平；T21 另开 | DSA 全核 SHAKE **维持现状**；禁止为「向量化完整度」硬上 SHA3 |
| **「能跑 ≠ 该合并」** | basemul 全链路 spike：向量正确但 **慢 40–60%** 后冻结；后继用隔离 Alg11 模块才回本 | 点积必须 **独立微探针 A/B**，禁止直接在 Sign 全链里赌 |
| **采样 rej** | Alg.7：剔除可向量；**compact 生产仍标量**（R5 未关） | RejUniform / RejEta：可做「半向量」A/B，不默认全向量 |
| **控制流密** | SampleInBall 类 | Fisher–Yates **保持标量**（低优先级） |

---

## 1. 算子落点分类（KeyGen + Sign）

### 1.1 明显应优先做向量版（类 A · 预期收益大 · 本波主攻）

| ID | 算子 | 出现 | 依据 |
|----|------|------|------|
| **V1** | `Reduce32` / `Caddq`（及组合 freeze） | KeyGen/Sign 乘加后 | ≡ Compress 类 per-lane；实现简单（Shift/Muls/Sub） |
| **V2** | NTT 域 **逐系数 mont 乘** + 累加 | KeyGen `Â·ŝ`；Sign `Â·ẑ`、`ĉ⊙ŝ` | 热路径；数学 per-lane。**但是**：KEM basemul 教训 → **必须先微探针 A/B**，胜出才嵌入 |
| **V3** | `Power2Round` | KeyGen | per-lane；跟在 INTT 后 |

**说明（V2 难点）**：AIV **无 int64 向量算术**（F203 Stage3 记录）。DSA `q≈2^23`，`a*b` 需 ~46 bit。不能「一次 `Mul(int32)` 再 Barrett」。候选实现：

- **V2-A**：3-limb（对齐现有 `MlDsaFold23` / Gather-NTT 根表进制）schoolbook + mont 语义收尾  
- **V2-B**：先向量化 **累加/Reduce32**，mont 暂标量（过渡收益）  
- **禁止**：截断 `Mul` 冒充 64-bit 积  

### 1.2 应做标量 vs 向量对照实验（不预设胜者）

| ID | 算子 | 预期 | 依据 |
|----|------|------|------|
| **E1** | V2 点积完整向量（3-limb） vs 标量 `MontgomeryReduce` | **未知**（KEM basemul 曾向量更慢） | 隔离微探针 + SIM tick |
| **E2** | `Decompose` / `MakeHint` / `PolyChkNorm` | 向量略优或持平 | 类 A 但 Sign 占比未必大 |
| **E3** | RejUniform / RejEta「Mins+compact」半向量 | compact 或仍标量 | 对齐 Alg.7 |
| **E4** | η/t0/z/w1 **pack** 真·向量 Gather 拼字 | **标量更可能胜** | 对齐 ByteEncode VEC=2 不采纳 |

### 1.3 本波明确不改（或仅文档冻结）

| ID | 算子 | 原因 |
|----|------|------|
| **X1** | SHAKE128/256 · Keccak-f1600 | ML-KEM：勿过度向量化；另战役（类 T21） |
| **X2** | SampleInBall | 控制流密、τ=60；收益差 |
| **X3** | ExpandA/Mask 的 **XOF 本体** | 绑在 X1；采样外壳可后续再拆 |
| **X4** | NTT/INTT | **已 Gather**；不再动 |
| **X5** | `SIGN_NTT=scalar` 对照核 | 保留 A/B 开关，非生产默认 |

---

## 2. 实验与修改波次

| Wave | 内容 | 门禁 | 通过准则 |
|------|------|------|----------|
| **W0** | 本计划 + INDEX 挂接 | 文档 | 分类与 F203 原则对齐 |
| **W1** | 微探针 `probe-f204-aiv-ntt-arith-vec`：`Reduce32`/`Caddq` scalar\|vec | CPU 0-diff + SIM tick A/B | 向量 tick **≤** 标量且正确 → 默认 vec |
| **W2** | 同探针：`PointwiseMont` scalar\|vec（先 V2-B 再 V2-A） | 同上 | 仅当 vec **明显快**（建议 ≥10% tick）才嵌 KeyGen/Sign |
| **W3** | 嵌 W1（及通过的 W2）进 KeyGen/Sign；ACVP CPU+SIM | 整包对拍 | tick 不回退到嵌前以上；pk/sk/sig 字节一致 |
| **W4** | E2 Decompose/Hint/ChkNorm 微探针 A/B | CPU+SIM | 胜者可选嵌入 Sign |
| **W5** | E4 pack 对照（可选、低优先级） | CPU+SIM | 预期维持标量；记录「不采纳」 |

每波产出：`STATUS.md` 表（impl · tick · wall · 判决 adopt/reject）。

---

## 3. 探针与开关约定

- 新微探针目录：`ascendc-tests/probe-f204-aiv-ntt-arith-vec/`  
- 环境/CMake：`ARITH_OP=reduce32|caddq|pointwise|decompose|makehint|chknorm|pack_w1` · `ARITH_IMPL=scalar|vector`  
- Golden：Host Dilithium 同款公式  
- SIM：`SIM_DIRECT=1`，记录 Total tick；**禁止**用 SIM wall 冒充 NPU  

嵌入 KeyGen/Sign 时用编译宏（例 `DSA_ARITH_VEC=1`），保留 scalar 回退便于回归。

---

## 4. 验收（subagent）

独立评审员按波次检查：

1. 分类是否误把 SHA3/bit-pack 推进「必向量」  
2. 每波是否有 CPU 0-diff + SIM A/B 表 + adopt/reject 判决  
3. 嵌入整包后 ACVP 是否仍绿、有无静默假绿  
4. 是否违反「无 int64 矢量 ⇒ 禁止假 Mul」  

---

## 5. 非目标

- Verify_internal  
- 设备 SHA3 向量后端  
- 真 UB+Gather 合并 pipe  
- 升 Γ / push（除非另令）  

更新：2026-09-29
