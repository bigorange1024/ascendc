# FIPS 204 ML-DSA-44 aiv-ntt — baseline-registry

**主题**：ML-DSA-44 · `route=aiv-ntt` · KeyGen_internal / Sign_internal / Verify_internal golden 登记  
**参数卡**：[`fips204-mldsa44-parameter-card.md`](fips204-mldsa44-parameter-card.md)  
**晋级门禁**：[`fips204-mldsa-incubating-liboqs-promotion-gate.md`](fips204-mldsa-incubating-liboqs-promotion-gate.md)  
**customspec（incubating）**：

- `examples/incubating/ml-dsa/ml-dsa-44/aiv-ntt/exp-fips204-mldsa-keygen-aiv-ntt-44/*-customspec.tex|md`
- `examples/incubating/ml-dsa/ml-dsa-44/aiv-ntt/exp-fips204-mldsa-sign-aiv-ntt-44/*-customspec.tex|md`
- `examples/incubating/ml-dsa/ml-dsa-44/aiv-ntt/exp-fips204-mldsa-verify-aiv-ntt-44/*-customspec.tex|md`

**stable**：尚无（待 NPU liboqs RT 绿后再 `#交付#`）。

**规则**：生成 `input/` / golden 的计算内核**仅**可调用下表已验证来源；缺项须停下补登记。

---

## 1. 生产 I/O（黑盒）

### 1.1 KeyGen_internal

| 角色 | 路径 | 尺寸 | 说明 |
|------|------|------|------|
| 输入 | `seed.bin` | 32 B × N×R | R=`RUN_ITERS` |
| 输出 / golden | `pk.bin` / `pk_golden.bin` | **1312** B × N | |
| 输出 / golden | `sk.bin` / `sk_golden.bin` | **2560** B × N | |

### 1.2 Sign_internal

| 角色 | 路径 | 尺寸 | 说明 |
|------|------|------|------|
| 输入 | `sk.bin` | 2560 B × N | |
| 输入 | `msg.bin` / `mlen.bin` / `rnd.bin` | 变长 / 4 B / 32 B × N（rnd×N×R） | prelen=0；det 时 rnd=0 |
| 输出 / golden | `sig.bin` / `sig_golden.bin` | **2420** B × N | |

### 1.3 Verify_internal

| 角色 | 路径 | 尺寸 | 说明 |
|------|------|------|------|
| 输入 | `pk.bin` / `sig.bin` / `msg.bin` / `mlen.bin` | × N | |
| 输出 / golden | `ok.bin` / `expect_ok.bin` | 4 B LE × N | 0=accept，1=reject |

---

## 2. 已验证计算块（golden / Host oracle）

| 计算块 | 用途 | 已验证来源 | 备注 |
|--------|------|------------|------|
| ACVP KeyGen | seed→pk/sk | `…/ML-DSA-keyGen-FIPS204/internalProjection.json` | parameterSet=**ML-DSA-44** |
| ACVP SigGen | sk/msg/rnd→σ | `…/ML-DSA-sigGen-FIPS204/internalProjection.json` | internal · det |
| ACVP SigVer | pk/σ/msg→ok | `…/ML-DSA-sigVer-FIPS204/internalProjection.json` | accept/reject |
| **liboqs RT** | 随机 ξ/M/rnd 全链 | `scripts/liboqs_mldsa_ref` + `incubating_mldsa_liboqs_roundtrip.sh` | CPU：N=1×3 + MI=2 **PASS**（2026-10-01）；NPU 待 |
| NTT LUT | Host 填 workspace | `vendor/aiv_ntt/generated/*` | 与 44 探针 ADOPT 同表 |

---

## 3. AI Core / MULTI_INST

| 档 | 配置 | 语义 |
|----|------|------|
| 单核 | `MULTI_INST=1`（默认） | `blockDim=1` |
| 多核 | `MULTI_INST=N`（≤40） | `blockDim=N`；禁 Host 串行 ×N |
| 吞吐 | `RUN_ITERS=R` | 1 launch × 每 AIV 串行 R |

---

## 4. 明确禁止

- 用 87/65 常量冒充 44（γ₁=2¹⁷、γ₂=/88、ĉ=32）。  
- Host liboqs 写默认生产 `output/`（KAT / RT 外层除外）。  
- SIM tick 冒充 NPU ΣTD；默认 SIM RT 不作门禁。

---

## 5. 验收入口

```bash
# 单算子 ACVP
MULTI_INST=1 RUN_ITERS=1 bash run.sh -r cpu -v Ascend910B4

# liboqs 闭环（推荐）
MLDSA_PARAM=44 CPU_TRIALS=1 SIM_TRIALS=0 bash scripts/incubating_mldsa_liboqs_roundtrip.sh
MLDSA_PARAM=44 NPU_TRIALS=1 bash scripts/cannlab/run_mldsa_liboqs_rt_from_agent.sh   # 机可用时
```

### 5.1 MULTI_INST 写出（与 87 同族）

SIM `MULTI_INST=2` liboqs RT（2026-10-02）：旧标量写可丢 pk / sk / Verify `ok` 整颗 32B；须 `pkLocal`/`skLocal`/`WriteOk`→`CopyWordsToGm`，且 Verify 含 reject。  
类门禁见 87 台账 §5.1 与 [`AscendC-MULTI_INST-标量GM写丢32B-知识库.md`](../notes/AscendC-MULTI_INST-标量GM写丢32B-知识库.md)（`D-HOST-GM-LOCAL-DATACOPY`）。

## 维护

变更 golden 来源 → 同步本表与 [`INDEX.md`](INDEX.md)。
