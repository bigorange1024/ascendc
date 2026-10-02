# FIPS 204 ML-DSA-87 aiv-ntt — baseline-registry

**主题**：ML-DSA-87 · `route=aiv-ntt` · KeyGen_internal / Sign_internal / Verify_internal 交付 golden 计算块登记  
**参数卡**：[`fips204-mldsa87-parameter-card.md`](fips204-mldsa87-parameter-card.md)  
**customspec（晋级源）**：

- `examples/incubating/ml-dsa/ml-dsa-87/aiv-ntt/exp-fips204-mldsa-keygen-aiv-ntt-87/*-customspec.tex`
- `examples/incubating/ml-dsa/ml-dsa-87/aiv-ntt/exp-fips204-mldsa-sign-aiv-ntt-87/*-customspec.tex`
- `examples/incubating/ml-dsa/ml-dsa-87/aiv-ntt/exp-fips204-mldsa-verify-aiv-ntt-87/*-customspec.tex`

**现行交付（2026-09-30 `#交付#`）**：

- `examples/stable/ml-dsa/ml-dsa-87/aiv-ntt/stable-fips204-mldsa-keygen-aiv-ntt-87`
- `examples/stable/ml-dsa/ml-dsa-87/aiv-ntt/stable-fips204-mldsa-sign-aiv-ntt-87`
- `examples/stable/ml-dsa/ml-dsa-87/aiv-ntt/stable-fips204-mldsa-verify-aiv-ntt-87`

**预研副本保留**：上列对应 `exp-*` 不变。

**规则**：生成 `input/` / golden 的计算内核**仅**可调用下表已验证来源；缺项须停下补登记。

---

## 1. 生产 I/O（黑盒）

### 1.1 KeyGen_internal

| 角色 | 路径 | 尺寸 | 说明 |
|------|------|------|------|
| 输入 | `seed.bin` | 32 B × `MULTI_INST` | ACVP ML-DSA-87 KeyGen seed |
| 输出 / golden | `pk.bin` / `pk_golden.bin` | 2592 B × N | |
| 输出 / golden | `sk.bin` / `sk_golden.bin` | 4896 B × N | |
| workspace | （设备） | 128 KiB × N | 含 per-inst NTT LUT（v1） |

### 1.2 Sign_internal

| 角色 | 路径 | 尺寸 | 说明 |
|------|------|------|------|
| 输入 | `sk.bin` | 4896 B × N | |
| 输入 | `msg.bin` / `mlen.bin` / `rnd.bin` | 变长 / 4 B / 32 B × N | Host 已做 Alg.2；det 时 rnd=0 |
| 输出 / golden | `sig.bin` / `sig_golden.bin` | 4627 B × N | |

### 1.3 Verify_internal

| 角色 | 路径 | 尺寸 | 说明 |
|------|------|------|------|
| 输入 | `pk.bin` / `sig.bin` / `msg.bin` / `mlen.bin` | × N | |
| 输出 / golden | `ok.bin` / `expect_ok.bin` | 4 B LE × N | 0=accept，1=reject |

中间 Â / poly / hint 等**禁止**作为交付 I/O。

---

## 2. 已验证计算块（golden / Host oracle）

| 计算块 | 用途 | 已验证来源 | 备注 |
|--------|------|------------|------|
| ACVP KeyGen 向量 | seed→pk/sk | `thirdparty/liboqs/tests/ACVP_Vectors/ML-DSA-keyGen-FIPS204/internalProjection.json` | parameterSet=ML-DSA-87 |
| ACVP SigGen 向量 | sk/msg/rnd→σ | `…/ML-DSA-sigGen-FIPS204/internalProjection.json` | internal · det · tg12 |
| ACVP SigVer 向量 | pk/σ/msg→ok | `…/ML-DSA-sigVer-FIPS204/internalProjection.json` | accept/reject |
| **liboqs RT** | 随机 ξ/M/rnd 全链 | `scripts/liboqs_mldsa_ref` + `incubating_mldsa_liboqs_roundtrip.sh` | CPU：N=1×3 + MI=2 **PASS**（2026-10-01）；NPU 待；见 [`fips204-mldsa-incubating-liboqs-promotion-gate.md`](fips204-mldsa-incubating-liboqs-promotion-gate.md) |
| NTT LUT（fwd/INTT） | Host 填 workspace | `vendor/aiv_ntt/generated/{constants,tables,intt_tables}.hpp` | 与探针 ADOPT 同表 |
| AscendC 设备路径 | 生产计算 | stable 目录 vendored 核 | **禁止**把 liboqs C 逐步移植当规格 |

---

## 3. AI Core / MULTI_INST（交付锁定）

| 档 | 配置 | 语义 |
|----|------|------|
| **单核单用例** | `MULTI_INST=1`（默认）或 `--aiv 1` | `blockDim=1`；1 份完整算子 |
| **满核每核一例** | `MULTI_INST=N`（910B3 量级 **N≤40**）或 `--aiv N` | `blockDim=N`；AIV[bid] 各跑 1 份；**禁** Host 串行 ×N |
| 业务核 | 不因 N 改写 | 仅 entry `GetBlockIdx` 步进 + Host 批 I/O |

---

## 4. 明确禁止

- golden 路径重写 NTT / ExpandA / SampleInBall 核心。
- Host SHAKE/liboqs 参与**默认生产**写 `output/`（VERIFY/KAT 除外）。
- 以「与探针源码同构」代替 I/O 等价验收。
- SIM tick 冒充 NPU ΣTD；升 Γ 须另授。

---

## 5. 验收脚本

| 命令 | 说明 |
|------|------|
| `MULTI_INST=1 bash run.sh -r cpu\|sim -v Ascend910B4` | 默认单实例 |
| `MULTI_INST=2 bash run.sh -r cpu -v Ascend910B4` | 多实例门禁（可选） |
| `MULTI_INST=1 bash run.sh -r npu -v Ascend910B3` | 单核实机 |
| `MULTI_INST=40 bash run.sh -r npu -v Ascend910B3` | 满核每核一例 |

### 5.1 MULTI_INST 写出门禁（NPU 2026-09-30 · SIM 2026-10-02）

| 树 | op | N=1 | N=2 | N=40 | 备注 |
|----|-----|-----|-----|------|------|
| incubating / stable | Sign / Verify | PASS | — | PASS | 早先 `dsa-mi`；Verify 须含 **reject**（防 expect=0 假绿） |
| incubating / stable | KeyGen（旧字节写 pk） | PASS | FAIL pk | FAIL pk | 失败核丢恰好 1×32B（多为 ρ）；sk 常对 |
| incubating / stable | KeyGen（`pkLocal`+`CopyWordsToGm`） | PASS | PASS | PASS | tip `902e3908`；仅修 pk **不够** |
| incubating | KeyGen（再 +`skLocal`+`CopyWordsToGm`） | PASS | PASS† | — | †SIM MI=2 · 2026-10-02：修 pk 后 sk 尾 32B 仍可丢 |
| incubating | Verify `WriteOk`（`kOkStrideBytes=32`） | PASS | PASS† | — | †SIM MI=2：accept(expect=0) 可假绿；reject 露馅 |

**类结论（禁当「只修 pk」个案）**：多 AIV 下标量 `__gm__ uint8` 写 Host 可见输出是系统性风险；默认 Local 拼包 + 32B 对齐 DataCopy；小状态 ≥32B 槽再 Host pack。  
深文 / 图谱：[`AscendC-MULTI_INST-标量GM写丢32B-知识库.md`](../notes/AscendC-MULTI_INST-标量GM写丢32B-知识库.md) · `rg-ascendc-engineering` · `D-HOST-GM-LOCAL-DATACOPY`。

---

## 维护

变更 golden 来源或新增计算块 → 同步本表与 [`INDEX.md`](INDEX.md)。
