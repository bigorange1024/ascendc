# frozen — 已冻结 / 废弃的 examples 实验

**前缀**：`frozen-exp-<简述>/`（从 `incubating/` 迁出）

**语义**：**路线关闭判决**。可**进入**阅读关闭说明；**禁止**将源码/路线/customspec **带出**到活跃 `exp-*`。

| Agent / 开发者 | 规则 |
|----------------|------|
| **可读（进门）** | `FROZEN.md`、`STATUS.md`、本 `INDEX.md`、`qa/` 纪要 |
| **禁止（出门）** | 将 frozen-exp 源码/路线/customspec **带入**活跃 `exp-*` / `stable-*` |

细则见 [.cursor/rules/ascendc-development.mdc](../../.cursor/rules/ascendc-development.mdc) §`**/frozen/`**；[研究路线与frozen治理.md](../../docs/notes/研究路线与frozen治理.md)。探针侧 frozen 见 [ascendc-tests/frozen/INDEX.md](../../ascendc-tests/frozen/INDEX.md)。

**冻结日期**：2026-06-11（stage12-mix 自 2026-06-10 起已标废弃）  
**共同背景**：在 F203 / Kyber NTT 中用 `Matmul<>` 高阶 API（融合 MIX 或纯 AIC Stage2），而非 `merged_kyber` FSM + `AicMmad`。

经验教训：[qa/2026-06/2026-06-11-…#NTT-Matmul](../../qa/2026-06/2026-06-11-ascendc-engineering-notes与数据搬运.md#ntt-matmul路线废弃冻结)

**替代路线**（**勿抄本 frozen 目录**）：

- [`../../history/history-exp-sepolyvec8-ntt-k8/`](../../history/history-exp-sepolyvec8-ntt-k8/HISTORY.md) — 原纯 \(k{=}8\) 批 NTT 对照（**已过时**，闲置）
- `ascendc-tests/history/ml-kem/ml-kem-1024/pass-fix-f203-2s1e-alg13-16171820-vec-k4-v2/` — Alg.13 行 16–20 向量全链路（探针）
- [`frozen-exp-fips203-mlkem-pke-alg13-16171820-2s1e-k4/`](frozen-exp-fips203-mlkem-pke-alg13-16171820-2s1e-k4/FROZEN.md) — 原 incubating 2s1e 预研（**2026-09-16 停用冻结**）
- **当前交付**：[`../../graph-tests/`](../../graph-tests/INDEX.md) Ops12 FIXED

---

## 2026-06-19 — 块紧凑 S0 路线否决

| 目录 | 原角色 | 冻结原因（摘要） |
|------|--------|------------------|
| [frozen-exp-mlkem-sepolyvec8-ntt-k4-block/](frozen-exp-mlkem-sepolyvec8-ntt-k4-block/) | Alg.13 行 16–17 块紧凑批 NTT exp | **A2 1:2 MIX** 下 Stage3 GM Gather 分散；ntt_study 1:1 结论不可迁移；仅 customspec、未实现 |

详见 `FROZEN.md`；探针侧同期否决见 [ascendc-tests/frozen/INDEX.md](../../ascendc-tests/frozen/INDEX.md) §2026-06-19；纪要 [qa/2026-06/2026-06-19-… §10](../../qa/2026-06/2026-06-19-ByteEncode12-only探针与prefetch实验.md#10-块紧凑-s0-路线否决)。

---

## 用例与冻结原因

### 2026-09-16 — ML-KEM-1024 Encrypt/Decrypt/Encaps/Decaps（stable + incubating）

| 目录 | 原角色 | 冻结原因（摘要） |
|------|--------|------------------|
| [frozen-stable-mlkem-1024-enc-decaps/](frozen-stable-mlkem-1024-enc-decaps/) | `examples/stable/…` Alg.14/15/20/21(+ct) | NPU 卡死 **根因未找到** → 本路线不可用 |
| [frozen-exp-mlkem-1024-enc-decaps/](frozen-exp-mlkem-1024-enc-decaps/) | `examples/incubating/…` 同代 exp 副本 | 同上 |
| [frozen-exp-fips203-mlkem-pke-alg13-16171820-2s1e-k4/](frozen-exp-fips203-mlkem-pke-alg13-16171820-2s1e-k4/) | Alg.13 行 16–20 2s1e 预研 | **不再使用**（停用；非卡死包） |

同日 **KeyGen** 与 **`exp-sepolyvec8-ntt-k8`**（已过时）→ [`../history/`](../history/INDEX.md)，**不**进 frozen。

### 2026-09-16 — ML-KEM-768 / 512 incubating 整包风险冻结

| 目录 | 原角色 | 冻结原因（摘要） |
|------|--------|------------------|
| [frozen-exp-mlkem-768-incubating/](frozen-exp-mlkem-768-incubating/) | `examples/incubating/ml-kem/ml-kem-768/`（E13–E21ct W4+glue） | Encaps/Decaps **NPU 卡死**风险未排除（768 未上机充分验证）；暂停活跃维护与上机入口 |
| [frozen-exp-mlkem-512-incubating/](frozen-exp-mlkem-512-incubating/) | `examples/incubating/ml-kem/ml-kem-512/`（E13–E21ct W4+glue） | 同上（512 未上机充分验证）；**不**建/推 stable-512 |

**继任活跃（examples 外）**：[`../../graph-tests/`](../../graph-tests/INDEX.md) Ops12 FIXED。探针树 `ascendc-tests/history/ml-kem/ml-kem-{768,512}/` **未**随迁。

---

### [frozen-exp-mlkem-f203-stage12-encode-matmul-mix/](frozen-exp-mlkem-f203-stage12-encode-matmul-mix/)

| 项 | 内容 |
|----|------|
| **原路径** | `examples/incubating/exp-mlkem-f203-stage12-encode-matmul-mix` |
| **CPU** | 部分（需两趟 launch 绕过 CrossCore 死锁） |
| **SIM** | ✗ encode 写 GM 失败 |
| **冻结类型** | **废弃**（2026-06-10 首次标废弃，2026-06-11 迁入 `frozen/`） |

**为何冻结**：

1. 采用 CANN **LeakyRelu 融合 MIX 模板**（`Matmul<>` + auto_gen），企图单 kernel 覆盖 Stage1 encode + Stage2 matmul。
2. AIV→AIC→AIV 阶段边界被模板封装，**workspace / Iterate / CrossCore 不透明**；CPU 无法忠实代表 SIM 同步语义。
3. SIM 上 encode 阶段写 GM 即失败；与 `merged_kyber` 手写 FSM（poly8-s123 CPU+SIM ✓）对比后放弃。
4. customspec PDF **勿再**作实现依据。

---

### [frozen-exp-mlkem-f203-stage2-int8-matmul-cube/](frozen-exp-mlkem-f203-stage2-int8-matmul-cube/)

| 项 | 内容 |
|----|------|
| **原路径** | `examples/incubating/exp-mlkem-f203-stage2-int8-matmul-cube` |
| **CPU** | ✓ `aicore=1` / `aicore=4` 对拍 |
| **SIM** | 未纳入验收 |
| **冻结类型** | **路线废弃中止**（2026-06-11） |

**为何冻结**：

1. 纯 AIC 隔离探针：`Matmul<>` 实现 F203 Stage2（`[16,256]×[256,512]`，LUT 在右），与 Alg13 宽表语义对齐。
2. 与 limb6 批 NTT 的紧凑左矩阵 `[2k,256]` / `AicMmad` **不是同一 GM 契约**；仅适合历史 golden 对照。
3. NTT 全链路拍板改用 `AicMmad`；本实验未跑 SIM，继续维护无交付价值。
4. 多核 tiling 扫参已迁至 `ascendc-tests/frozen/frozen-int8-matmul-cube-*`（同属废弃路线）。
