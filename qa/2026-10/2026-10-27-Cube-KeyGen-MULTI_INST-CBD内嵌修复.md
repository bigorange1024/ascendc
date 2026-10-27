# 2026-10-27 · Cube KeyGen MULTI_INST 正确性 · CBD 内嵌修复

关键字：**Cube KeyGen N20 CORR_FAIL** · **MULTI_INST** · CBD `GetBlockIdx` · SIM→NPU · **卡时不用了**

## 现象（HiDevLab NPU + 本机 SIM 同构）

- 仅 **ML-KEM Cube KeyGen** `MULTI_INST>1` 失败（512/768/1024）；Encaps/Decaps Cube 满核绿。
- inst0：`ek/dk max=0`；inst≥1：`t̂` 全 0、ρ 正确 → 对拍 max=255。
- SIM `MULTI_INST=2` 中检：`sIn/eIn/sNtt/eNtt=0`，`aHat/rho` 非 0。

## 根因

`SamplePolyCbd3Batch4` / `SamplePolyCbd2Batch8` 在 `F203_CBD_BLOCK_DIM==1` 时用外层 `GetBlockIdx()`：

- `blockIdx != 0 → return`（本意挡同组 AIV1）
- 外层 `MULTI_INST` 下 AIV 全局号为 0,2,4,… → **仅 inst0 跑 CBD**，ŝ/ê 不写

Â/ρ 走 SHAKE `ProcessInline`，故仍正确。与 [`F203-KeyGen-prep双AIV与SHAKE内嵌技术总结.md`](../../docs/notes/F203-KeyGen-prep双AIV与SHAKE内嵌技术总结.md) 同类。

## 修法

`F203_CBD_BLOCK_DIM==1` 时强制 `DataCopy(..., blockIdx=0)` 跑满 batch（内嵌语义）。  
stable 下 KEM/PKE cube KeyGen 的 eta3/eta2 vendor 副本均已改。  
另：compute 与 KemTail 间补 `SyncAll`（512/768/1024 KEM）。

## 验证

| 用例 | 结果 |
|------|------|
| SIM 512 MI=2 / MI=1 | **PASS** |
| SIM 768 MI=2 | **PASS** |
| SIM 1024 MI=2 | **PASS** |
| **NPU** 512/768/1024 Cube KeyGen **N=20** | **PASS**（inst0…19 ek/dk max=0） |
| **NPU** 512/768/1024 Cube KeyGen **N=1** | **PASS** |

SIM 证据：`/opt/cursor/artifacts/cube-keygen-mi-cbd-fix/`。  
NPU stamp：`cbd_kg_n20_20261027T030027Z`（HiDevLab · [`../artifacts/cbd_kg_n20_20261027T030027Z/`](../artifacts/cbd_kg_n20_20261027T030027Z/)）。  
§4 Cube KeyGen 行已去 †，矩阵 **36/36 PASS**。

**卡时不用了**（本刀正确性点验已闭环）。
