# examples/stable/ml-kem/ml-kem-1024 — ML-KEM-1024 定型（stable-*）

**参数组**：FIPS 203 **ML-KEM-1024**（k=4）。  
**上级**：[../INDEX.md](../INDEX.md) · [../../INDEX.md](../../INDEX.md)  
**状态（2026-09-17）**：**Ops12 双路线 12× `stable-*` 已晋级**（自 incubating 复制；本轮门禁 SIM）。

## 现行交付

| 路线 | 目录 | 算子数 |
|------|------|--------|
| **cube-ntt**（MIX Cube） | [cube-ntt/](cube-ntt/INDEX.md) | 6（PKE×3 + KEM×3） |
| **aiv-ntt**（纯 AIV） | [aiv-ntt/](aiv-ntt/INDEX.md) | 6（PKE×3 + KEM×3） |

| 项 | 说明 |
|----|------|
| customspec | 各 `stable-*-实现方案-customspec.{tex,pdf}` |
| baseline-registry | `docs/specs/fips203-mlkem1024-*-baseline-registry.md`（已注现行路径） |
| 自包含 | 仅 `library/shared` + CANN/`scripts/`；禁 incubating/graph-tests/thirdparty 编译依赖 |
| 本轮验收 | Part A 单算子 SIM vs liboqs；Part B KEM kg+ep+dp roundtrip；**暂不上 NPU** |

## 历史指针

| 原算子 | 去向 |
|--------|------|
| 旧 PKE / KEM **KeyGen** | [`../../../history/`](../../../history/INDEX.md) |
| 旧 Encrypt / Decrypt / Encaps / Decaps(+ct) | [`../../../frozen/frozen-stable-mlkem-1024-enc-decaps/`](../../../frozen/frozen-stable-mlkem-1024-enc-decaps/FROZEN.md) |

预研残留积木：[`../../../incubating/ml-kem/ml-kem-1024/`](../../../incubating/ml-kem/ml-kem-1024/)（仍保留；非 stable 编译依赖）。

## 维护

新版本须 `stable-*-vN` 复制晋级；旧版在本 INDEX 标 **已取代**。**禁止**从 frozen 抄码。
