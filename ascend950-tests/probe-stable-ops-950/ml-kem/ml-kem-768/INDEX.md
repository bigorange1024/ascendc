# examples/stable/ml-kem/ml-kem-768 — ML-KEM-768 定型（stable-*）

**参数组**：FIPS 203 **ML-KEM-768**（k=3）。  
**上级**：[../INDEX.md](../INDEX.md) · [../../INDEX.md](../../INDEX.md)  
**状态（2026-09-18）**：**Ops12 双路线 12× `stable-*` 已晋级**（自 incubating 复制；本轮门禁 SIM；NPU 延后）。

## 现行交付

| 路线 | 目录 | 算子数 |
|------|------|--------|
| **cube-ntt**（MIX Cube） | [cube-ntt/](cube-ntt/INDEX.md) | 6 |
| **aiv-ntt**（纯 AIV） | [aiv-ntt/](aiv-ntt/INDEX.md) | 6 |

| 项 | 说明 |
|----|------|
| customspec | 各 `stable-*-实现方案-customspec.{tex,pdf}` |
| baseline-registry | `docs/specs/fips203-mlkem768-*-baseline-registry.md` |
| 自包含 | 仅 `library/shared` + CANN/`scripts/` |
| 本轮验收 | Part A 单算子 CPU+SIM；Part B KEM RT；**暂不上 NPU** |
| 晋级源 | [`../../../incubating/ml-kem/ml-kem-768/`](../../../incubating/ml-kem/ml-kem-768/) |

## 维护

新版本须 `stable-*-vN` 复制晋级；**禁止**从 frozen 抄码。
