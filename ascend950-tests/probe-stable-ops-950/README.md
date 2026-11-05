# probe-stable-ops-950 — 自研 `examples/stable` 算子 · Ascend **950** 适配树

| 项 | 说明 |
|----|------|
| **定位** | 把本仓 **stable** ML-KEM Ops12 + ML-DSA aiv/cube 迁到 `ascend950-tests/`，按 **CANN 9.1 / Ascend950PR** 改默认 SOC 与环境 |
| **不是** | 第三方批处理树（`probe-f203-mlkem-batch-950` / `probe-f204-mldsa-batch-950`） |
| **源** | 自 `examples/stable/{ml-kem,ml-dsa}` 复制（已剔 build/sim_log/npuchk）；**不回写**改 910 的 `examples/stable` |
| **默认 SOC** | `Ascend950PR_9599`（可用 `-v` / `SOC_VERSION` 覆盖） |
| **CANN** | 必须 `source scripts/ascend950/use-cann91.sh`（各 `run.sh` 已自动注入） |

## 目录

```text
probe-stable-ops-950/
├── README.md · STATUS.md
├── scripts/
│   ├── adapt_stable_for_950.py      # 幂等适配（已跑过）
│   └── run-matrix-failfast.sh       # 矩阵；默认一错即停
├── ml-kem/   # 36 × run.sh（Ops12）
└── ml-dsa/   # 18 × run.sh（44/65/87 × aiv/cube；不含 shard）
```

## 真机（950PR）— **FAIL-FAST**

用户开服务器后：

```bash
cd /path/to/ascendc
source scripts/ascend950/use-cann91.sh
export ASCEND_DEVICE_ID=0

# 1) 先冒烟（2 个 Encaps）；任一失败立刻停
bash ascend950-tests/probe-stable-ops-950/scripts/run-matrix-failfast.sh smoke

# 2) 冒烟绿后再 Ops12；仍是一错即停，不要关 FAIL_FAST
bash ascend950-tests/probe-stable-ops-950/scripts/run-matrix-failfast.sh kem-ops12

# 单测
ONLY=smoke-ep-cube-768 bash ascend950-tests/probe-stable-ops-950/scripts/run-matrix-failfast.sh smoke
```

日志：`probe-stable-ops-950/runs/failfast-<stamp>/`（`SUMMARY.md` + 每用例 `.log`）。

**硬规则**：发现第一个错误 → 停 → 全面改 → 再测。禁止傻等整矩阵跑完。

## 单算子

```bash
source scripts/ascend950/use-cann91.sh
cd ascend950-tests/probe-stable-ops-950/ml-kem/ml-kem-768/cube-ntt/stable-fips203-mlkem-kem-encaps-cube-ntt-k3
bash run.sh -r npu -v Ascend950PR_9599
```

## 硬禁

1. 不要用本树 `Ascend910*` npu/sim 结果当 950 验收（除非 `ALLOW_910_SOC=1` 做对照实验）。  
2. 不要把本树改动 merge 回 `examples/stable` 而不经评审。  
3. 不要与批处理 `ops/s` 混表；本树正确性/时延另记 STATUS。  
4. **Agent**：未经用户允许 **不推送、不分叉**。
