# 2026-09-17 · incubating Ops12 NPU×10 + stable 晋级准备

## 关键词

Ops12 · incubating · NPU×10 · Task Duration · stable 晋级 · cube-ntt · aiv-ntt · SIM 验收

## 1. incubating Ops12 NPU 正确性 + lean msprof

- **实验**：ML-KEM-1024 incubating 双路线 12 算子（PKE/KEM × cube-ntt/aiv-ntt）真机正确性与性能。
- **门禁**：每算子编 1 次 + `SKIP_BUILD` 正确性 10 轮 + 1× lean msprof；平台 CANNLab 910B3。
- **结果**：**12/12 PASS**，hang=0，fail=0。
- **产物**：[`../artifacts/incubating-ops12-npu10-20260917/`](../artifacts/incubating-ops12-npu10-20260917/) · `/opt/cursor/artifacts/incubating_ops12_npu10_SUMMARY.md`
- **驱动**：`scripts/cannlab/incubating_ops12_npu10_taskdur.sh`
- **备注**：首轮 aiv 因 `ASCENDC_CASE_SUPPORTS_NPU=0` 被拒；修 `run.sh` 默认 flag 后重跑全绿。

### Σ Task Duration（µs）

| 路线 | kg | enc | dec | kk | ep | dp |
|------|-----:|-----:|-----:|-----:|-----:|-----:|
| cube-ntt | 580.132 | 574.352 | 453.989 | 681.114 | 604.092 | 1098.462 |
| aiv-ntt | 781.775 | 1198.524 | 320.466 | 838.737 | 1253.065 | 1628.072 |

已写入 [`../active_metrics_summary.md`](../active_metrics_summary.md) **B2** / **A2a**。

## 2. stable 晋级（#交付#）

用户要求进入最终步：从 incubating Ops12 **复制晋级** `examples/stable/ml-kem/ml-kem-1024/{cube-ntt,aiv-ntt}/stable-*`。

| 约束 | 约定 |
|------|------|
| 规格先 | 各 `stable-*-实现方案-customspec.tex`（由 incubating customspec 改写路径/交付语义）；12/12 PDF 已编 |
| 自包含 | 仅 `library/shared` + CANN/`scripts/`；禁 incubating/graph-tests/thirdparty 编译依赖 |
| 注释 | 自研中文注释与实现同轮；晋级时补「stable 交付副本」文件头 |
| 本轮验收 | **仅 SIM**：Part A 单算子 vs liboqs；Part B KEM kg+ep+dp roundtrip；**暂不上 NPU**；**不推送**除非用户说推送 |

baseline-registry：六份 `docs/specs/fips203-mlkem1024-*-baseline-registry.md` 已注「现行交付」双路线路径。

### 目录落地

- `examples/stable/ml-kem/ml-kem-1024/cube-ntt/stable-fips203-mlkem-*-cube-ntt-k4/` ×6
- `examples/stable/ml-kem/ml-kem-1024/aiv-ntt/stable-fips203-mlkem-*-aiv-ntt-k4/` ×6
- INDEX：`examples/stable/INDEX.md` · `ml-kem-1024/INDEX.md` · 各路线 INDEX


## 3. SIM 验收（stable Ops12）

| 门禁 | 结果 |
|------|------|
| Part A 单算子 vs liboqs | **12/12 PASS**（SIM_DIRECT=1） |
| Part B KEM roundtrip | **cube PASS · aiv PASS**（kg+ep+dp accept/reject） |
| NPU | 未做（待用户授权） |
| 推送 | 未做（待用户说推送） |

产物：[`../artifacts/stable-ops12-sim-20260917/`](../artifacts/stable-ops12-sim-20260917/) · `/opt/cursor/artifacts/stable-ops12-sim-20260917/`

## 4. stable Ops12 NPU×10 + KEM roundtrip（同日续）

| 门禁 | 结果 |
|------|------|
| 正确性×10 + lean msprof | **12/12 PASS** hang=0；Σ Task Duration 见 [`../artifacts/stable-ops12-npu10-20260917/`](../artifacts/stable-ops12-npu10-20260917/) |
| KEM roundtrip NPU | **cube PASS · aiv PASS**（kg→ep→dp accept/reject）；[`../artifacts/stable-ops12-kem-rt-20260917T082030Z/`](../artifacts/stable-ops12-kem-rt-20260917T082030Z/) |
| 吞吐 throughput | **未测**（仅有 Σus→反推 ops/s）；记入 [`../TODO.md`](../TODO.md) **T-npu-throughput**，之后择机补测 |

## 6. 下一主线：ML-KEM-512 + 768（一口气）

用户要求规划一口气完成。**不要**解冻 `frozen-exp-mlkem-{512,768}-incubating` 当上机默认。  
以 **1024 Ops12 已绿路径**为模板按 k=2/k=3 派生；验收漏斗与 1024 同构（SIM Part A/B → NPU×N+RT → `#交付#`）。  
细则见 [`AGENT_HANDOFF.md`](../../AGENT_HANDOFF.md)；TODO：**T512** / **T768**。

## 7. 768 cube-ntt Encrypt 族收口（同日续）

**实验**：ML-KEM-768 cube-ntt Encrypt / Encaps / Decaps（CPU + `SIM_DIRECT=1`）vs liboqs。  
**门禁**：正确性 max=0。

| 根因 | 证据 | 修复 |
|------|------|------|
| `EncPrepPhaseBody` 仍 `k!=4` | device `c1` 全零；`c2`≡μ-only | → `k!=3`（encrypt/encaps/decaps prep） |
| Decaps `kHOff`/`kZOff` 仍 1024 | GetValue offset 3136 > dk 2400 | → 2336 / 2368 |

768 cube Ops12：**6/6 PASS**。产物：`qa/artifacts/ops12-derive-512-768/fix-768-cube.md` · `sim/results.tsv`。

**512 cube pke-encrypt**：非同根因；device≡Host Alg.14，但 `fixture/c.bin` 全零占位导致 verify 假红。写 Host c→fixture 后 CPU+SIM PASS（tick 421250）。见 `fix-512-cube-encrypt.md`。

**未提交/推送**（等用户指令）。
