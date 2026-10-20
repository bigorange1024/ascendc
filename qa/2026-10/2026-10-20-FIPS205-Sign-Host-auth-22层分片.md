# 2026-10-20 · FIPS205 Sign Host · HT auth 22 层分片

## 人话：有没有优化效果？

| 对照 | 有没有效果 | 说明 |
|------|------------|------|
| **整签 vs 实测 baseline（WOTS_PK_BATCH=ON）** | **有，极大** | N35：**351929→84407** µs，**−76.0%** |
| **整签 vs 旧 OFF 基线 407218** | **有** | **−79.3%**（84407/407218） |
| **分片自加速 η（shard N1→N35）** | 中等 | η≈**4.66**（N1 已含 45×launch 税；垂直切片 η≈22.6） |
| **N=1 开分片** | 略慢 | +11.8%（Host 税无并行可摊） |

## 命题

`SLH_SIGN_AUTH_SHARD`：FORS 后对 `layer=0..21` 跑 auth 7 叶 SHARD→`aclrtSynchronizeStream`→REDUCE（+WotsSign/PkFromSig）；禁设备 SyncAll。

| 项 | 值 |
|----|-----|
| tip | `3b1b08bb` |
| stamp | `sign_auth_shard_npu_20261020T081648Z` |
| 口径 | ΣTD←msprof（45 次 launch 累加）；禁 wall |
| CPU | MI=5 twin · liboqs golden PASS |
| NPU corr | MI=5 PASS（payload 先跑） |

## NPU 结果（lean · 5/5）

| tag | N | ΣTD (µs) | η | vs 实测 ON | vs 名义 346208 |
|-----|--:|---------:|--:|-----------:|---------------:|
| baseline（单 launch） | 1 | **351929** | — | 0% | 101.7% |
| shard | 1 | 393604 | 1.00 | **+11.8%** | 113.7% |
| shard | 5 | 138818 | 2.84 | −60.6% | 40.1% |
| shard | 7 | 120583 | 3.26 | −65.7% | 34.8% |
| shard | **35** | **84407** | **4.66** | **−76.0%** | **24.4%** |

### 读数备注

- 剩余 ~84 ms：FORS 头 + 22×WotsSign + REDUCE Hash + Host 45×launch 税；auth WOTS 链已大幅摊薄。
- 相对垂直切片单层 η22.6：整签 η 被非 auth 段稀释属预期。

## 复现

```bash
# CPU
SLH_MODE=sign SLH_SIGN_AUTH_SHARD=1 MULTI_INST=5 \
  bash examples/incubating/slh-dsa/shake/slh-dsa-shake-128f/aiv/exp-fips205-slhdsa-sign-aiv-128f/run.sh -r cpu -v Ascend910B4

# NPU lean
ROOT=/mnt/workspace/ascendc SOC_VERSION=Ascend910B3 SIGN_BASE_US=346208 \
  bash scripts/hidevlab/sign_auth_shard_npu_lean.sh
```

## 机时

本刀交付齐 → **不用了**。
