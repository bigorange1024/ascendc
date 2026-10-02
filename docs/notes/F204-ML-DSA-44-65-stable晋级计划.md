# ML-DSA-44 / 65 · aiv-ntt · stable 晋级计划

**状态**：D0–D5 完成并已推送（2026-10-02 · `d248774c`）；NPU RT 仍待。  
**用户钉死**：先写文档 → 再写/复制代码 → 再测；**禁止**擅自分叉 / commit / push（须明示授权）。  
**范围**：把已 Stop 的 incubating `exp-fips204-mldsa-{keygen,sign,verify}-aiv-ntt-{44,65}` **复制晋级**为 `examples/stable/.../stable-*`；**禁止**从 87 改常量硬套。

**对照**：[`F204-ML-DSA-多参数组-aiv-ntt-工作模式.md`](F204-ML-DSA-多参数组-aiv-ntt-工作模式.md) · [`fips204-mldsa-incubating-liboqs-promotion-gate.md`](../specs/fips204-mldsa-incubating-liboqs-promotion-gate.md) · [`AscendC-MULTI_INST-标量GM写丢32B-知识库.md`](AscendC-MULTI_INST-标量GM写丢32B-知识库.md)

---

## 0. 为何现在可以晋级（证据边界）

| 证据 | 44 | 65 | 说明 |
|------|----|----|------|
| 探针链 CT Stop | ✓ | ✓ | KeyGen/Sign/Verify 均 Stop |
| CPU ↔ liboqs RT（含 MI=2 + reject） | ✓ | ✓ | 晋级正确性主证据 |
| SIM ↔ liboqs RT MI=1/2（含 reject） | ✓ | ✓ | Cloud 旁证；Sign 贵，不作默认重复 |
| NPU ↔ liboqs RT | ✗ | ✗ | 国庆无卡；**不阻塞本计划落树**，阻塞「宣称 NPU 交付已齐」 |
| baseline-registry 定稿 | ✓ | ✓ | 晋级硬卡点已满足 |

**口径**：本轮在 stable 落树 + CPU（必要时短 SIM）验收 = **可维护的 stable 源**；**不得**在 NPU 未绿时写「满核真机已交付」话术。有卡后补 NPU RT，再刷新 STATUS / `#交付#` 叙事。

---

## 1. 必须吸取的坑（写码/复制前背诵）

来自 SIM MI=2 实踩与工程 RG（`D-HOST-GM-LOCAL-DATACOPY`）：

| # | 教训 | 晋级硬动作 |
|---|------|------------|
| 1 | 标量 `__gm__ uint8` 写在 MULTI_INST≥2 可丢**整颗 32B** | KeyGen：**pkLocal + skLocal** + `CopyWordsToGm`；禁半成品写 GM 再读回吸收 |
| 2 | **修一面不够**（pk 绿≠sk 安全；sk 绿≠ok 安全） | 复制后逐算子扫写出面；三算子都过检查单才算该参数组晋级完成 |
| 3 | accept（expect=0）可假绿 | Verify 验收必须含 **reject**；设备 `kOkStrideBytes≥32` + Host pack |
| 4 | MI=1 / 仅 CPU 关不了多 AIV 写出门 | 最低：CPU MI=2 liboqs RT；有机再 NPU MI≥2 |
| 5 | 87 私藏 `CopyWordsToGm`、44/65 漏移植 | 每个参数组引擎**自带**公开 `CopyWordsToGm`（KeyGen engine / Verify fwd） |
| 6 | Sign SIM 极慢 | 晋级默认 **CPU RT**；SIM 仅抽检或沿用已有旁证，不默认重跑 Sign×三参数 |

检查单全文：[`AscendC-MULTI_INST-标量GM写丢32B-知识库.md`](AscendC-MULTI_INST-标量GM写丢32B-知识库.md) §5。

---

## 2. 命题切分（避免贪多）

多参数组规矩仍是「一算子一刀」做**新能力**；本命题是 **晋级复制**，按**参数组**收束更干净：

| 阶段 | 内容 | 完成判据 |
|------|------|----------|
| **D0 文档**（本篇 + 门禁/INDEX） | 路径、spec、检查单、测试矩阵 | 文档齐；**尚未**建 `stable/ml-dsa-44` 等目录 |
| **D1 代码 · 仅 44** | 复制三算子 → rename → 写出审计 | 树存在；检查单全勾 |
| **D2 测试 · 44** | CPU liboqs RT MI=1 + MI=2（含 reject） | `liboqs_mldsa_vs` 全 PASS |
| **D3 代码 · 仅 65** | 同 D1 | 同上 |
| **D4 测试 · 65** | 同 D2 | 同上 |
| **D5 收束** | 刷新 stable INDEX / STATUS / 门禁；**等用户授权再 commit/push** | 工作树干净意图明确 |

**禁止**：D1 未测完就开 D3；把 44+65 十二个目录一次糊完再测；无文档开拷。

---

## 3. 复制映射（源 → 目标）

### 3.1 ML-DSA-44

| 源（incubating · 勿改坏） | 目标（stable · 新建） | 绑定 customspec（晋级后保留/改名） |
|---------------------------|----------------------|-----------------------------------|
| `.../exp-fips204-mldsa-keygen-aiv-ntt-44/` | `examples/stable/ml-dsa/ml-dsa-44/aiv-ntt/stable-fips204-mldsa-keygen-aiv-ntt-44/` | `exp-...-keygen-...-44-吞吐-customspec.md` → `stable-...-keygen-...-44-吞吐-customspec.md` |
| `.../exp-fips204-mldsa-sign-aiv-ntt-44/` | `.../stable-fips204-mldsa-sign-aiv-ntt-44/` | 同理 sign |
| `.../exp-fips204-mldsa-verify-aiv-ntt-44/` | `.../stable-fips204-mldsa-verify-aiv-ntt-44/` | 同理 verify |

registry：[`fips204-mldsa44-aiv-ntt-baseline-registry.md`](../specs/fips204-mldsa44-aiv-ntt-baseline-registry.md)  
参数卡：[`fips204-mldsa44-parameter-card.md`](../specs/fips204-mldsa44-parameter-card.md)

### 3.2 ML-DSA-65

| 源 | 目标 | customspec |
|----|------|------------|
| `exp-fips204-mldsa-*-aiv-ntt-65/` | `examples/stable/ml-dsa/ml-dsa-65/aiv-ntt/stable-fips204-mldsa-*-aiv-ntt-65/` | `*-吞吐-customspec.md` 改前缀 `stable-` |

registry / 参数卡：65 对应文件。

### 3.3 复制时排除

`build/` · `out/` · `output/` · `input/` · `sim_log/` · `npuchk/` · `cceprint/` · `*.o` · 本机 host 二进制；**保留** `include/` `scripts/` `run.sh` `main.cpp` `CMakeLists*` `vendor/` `customspec`。

`exp-*` **原目录保留不动**（delivery：晋级是复制不是移动）。

---

## 4. 复制后写出审计表（每参数组填一次）

| 算子 | 审计项 | 44 期望 | 65 期望 | 44 实勾 | 65 实勾 |
|------|--------|---------|---------|---------|---------|
| KeyGen | `pkLocal` + `CopyWordsToGm(pk)` | 有 | 有 | ✓ 2026-10-02 | ✓ 2026-10-02 |
| KeyGen | `skLocal` + `PolyEtaPackLocal`/`PolyT0PackLocal` + `CopyWordsToGm(sk)` | 有 | 有 | ✓ | ✓ |
| KeyGen | 引擎 `CopyWordsToGm` **public** | 有 | 有 | ✓ | ✓ |
| KeyGen | **无**「写 GM pk 再读回做 H(pk)」 | 无 | 无 | ✓（本地拼 pk） | ✓ |
| Sign | Host 可见 sig 写出路径（若有标量 GM 字节写 → 改 DataCopy） | 审计通过 | 审计通过 | 保留 PackSig 标量写（incubating MI=2 已绿；另立） | 同左 |
| Verify | `WriteOk(..., ops)` + `fwd->CopyWordsToGm` | 有 | 有 | ✓ | ✓ |
| Verify | `kOkStrideBytes=32`；入口 `ok+u*stride`；Host pack 4×N | 有 | 有 | ✓ | ✓ |
| Verify | 测试含 reject | 门禁 | 门禁 | D2 PASS | D4 PASS |

incubating 44/65 **当前已含** pk/sk/ok 修法（2026-10-02）；复制后应**原样保留**，禁止在 rename 时回退到标量写。

---

## 5. 测试矩阵（代码之后）

对 **每个参数组**（先 44 后 65）：

```bash
# 走 incubating RT 脚本；用 *_OVERRIDE 指到新 stable 树（脚本内部变量名）
ROOT=$(pwd)   # 仓库根
P=44          # 或 65
BASE="${ROOT}/examples/stable/ml-dsa/ml-dsa-${P}/aiv-ntt"
export KEYGEN_DIR_OVERRIDE="${BASE}/stable-fips204-mldsa-keygen-aiv-ntt-${P}"
export SIGN_DIR_OVERRIDE="${BASE}/stable-fips204-mldsa-sign-aiv-ntt-${P}"
export VERIFY_DIR_OVERRIDE="${BASE}/stable-fips204-mldsa-verify-aiv-ntt-${P}"

MULTI_INST=1 MLDSA_PARAM=${P} CPU_TRIALS=1 SIM_TRIALS=0 \
  bash scripts/incubating_mldsa_liboqs_roundtrip.sh

MULTI_INST=2 MLDSA_PARAM=${P} CPU_TRIALS=1 SIM_TRIALS=0 \
  bash scripts/incubating_mldsa_liboqs_roundtrip.sh
```

（若日后给脚本加 `TREE_KIND=stable` 默认路径：先改本文档再改脚本。）

| 档 | 必须 | 可选 |
|----|------|------|
| CPU MI=1 KG→Sign→VFY± | ✓ | |
| CPU MI=2 同上（含 reject） | ✓ | |
| SIM | | 沿用已有旁证；不默认重跑 Sign |
| NPU | | 有卡后再跑；通过前不写「真机交付齐」 |

单算子冒烟（调试）：`MULTI_INST=2 bash run.sh -r cpu -v Ascend910B4`（Verify 再跑 `VERIFY_TC=reject`）。

---

## 6. 索引与收束产物（测绿后）

- [`examples/stable/ml-dsa/INDEX.md`](../../examples/stable/ml-dsa/INDEX.md)：增加 44/65 行  
- `examples/stable/ml-dsa/ml-dsa-{44,65}/INDEX.md` + `aiv-ntt/INDEX.md`（对齐 87）  
- 刷新本计划状态勾选；更新 promotion-gate「44/65 stable 树已落 / NPU 仍待」  
- **不**自动 commit/push

---

## 7. 明确不做

- 从 87 stable **改常量**冒充 44/65  
- 无写出审计就宣称晋级完成  
- 无用户授权的 git branch / commit / push  
- 把 SIM Sign 全量重跑当成晋级硬门禁  
- 无 NPU 证据却写满核 ΣTD「已交付」

---

## 8. 进度勾选

- [x] D0 本文 + 门禁/INDEX 指针  
- [x] D1 44 三算子复制 + 写出审计  
- [x] D2 44 CPU RT MI=1/2  
- [x] D3 65 三算子复制 + 写出审计  
- [x] D4 65 CPU RT MI=1/2  
- [x] D5 索引收束；已 push `main`（`c04c541a` docs + `d248774c` stable 树）

*2026-10-02：初稿；用户要求先文档后代码、吸取 MULTI_INST 32B 教训、禁擅自推送。*
