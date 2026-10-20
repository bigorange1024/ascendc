# 2026-10-20 · Sign-256f + stable-192 · WOTS_PK_BATCH

## 人话

| 刀 | 结果 |
|----|------|
| incubating Sign-**256f**（kN=32 / kLen=67） | N1K1 **1468234→1364297 µs（−7.1%）** |
| stable Sign-**192f**（kN=24 / kLen=51） | N1K1 **675571→647020 µs（−4.2%）**（与 incubating 192f 同量级） |
| 默认 | 两树 **NPU 默认 ON**；CPU/SIM 仍 OFF |

## 改动

### incubating Sign-256f
- 接线 `XmssNode`←`WotsPkChainsFillBatch`；补 `kLen`
- lean：`scripts/hidevlab/sign_256f_wots_pk_batch_npu_lean.sh`
- stamp `sign_256f_wots_pk_batch_npu_20261020T093453Z`

### stable SHAKE-192f/192s × KeyGen/Sign/Verify
- `slh_params.hpp`：`kN` **16→24**
- `slh_sign_batch_k.hpp`：`kWotsLen128=51`、`kHtCrossTile=2`（对齐 incubating）
- `XmssNode` 接线；lean：`stable_sign_192f_wots_pk_batch_npu_lean.sh`
- stamp `stable_sign_192f_wots_pk_batch_npu_20261020T093641Z`

## NPU（Ascend910B3 · tip `5fd98295`）

| 树 | WOTS_PK=0 | WOTS_PK=1 | Δ |
|----|----------:|----------:|--:|
| incubating 256f Sign | 1468234 | **1364297** | **−7.08%** |
| stable 192f Sign | 675571 | **647020** | **−4.23%** |

corr：四格均 PASS。口径 ΣTD←msprof；禁 wall。

## CPU（Cloud）

| 用例 | WOTS_PK=1 |
|------|-----------|
| incubating 256f Sign | PASS |
| stable 192f Sign / KeyGen / Verify | PASS |

## 对照表（本系列）

| 树 | 相对加速 |
|----|--------:|
| incubating/stable 128f | −11%～−15% |
| incubating/stable 192f | **≈−4.2%** |
| incubating 256f | **−7.1%** |

## 机时

本刀交付齐 → **不用了**。

---

## 续 · stable Sign-256f（同日）

| 项 | 值 |
|----|-----|
| 改动 | `kN` 16→32；batch_k len=67/tile=2；XmssNode 接线；256f/256s × KG/Sign/Ver |
| stamp | `stable_sign_256f_wots_pk_batch_npu_20261020T095025Z` · tip `2757b279` |
| NPU N1K1 | OFF **1468109** → ON **1364286** µs（**−7.07%**） |
| 默认 | **NPU 默认 ON**（与 incubating 256f 一致） |
| CPU | Sign/KeyGen/Verify WOTS_PK=1 **PASS** |

### 全系列对照（更新）

| 树 | 相对加速 |
|----|--------:|
| 128f | −11%～−15% |
| 192f | ≈−4.2% |
| incubating/stable **256f** | **≈−7.1%** |
