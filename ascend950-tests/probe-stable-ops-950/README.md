# probe-stable-ops-950 — 自研 `examples/stable` 算子 · Ascend **950** 适配树

| 项 | 说明 |
|----|------|
| **定位** | 把本仓 **stable** 能上 950 的算子迁到 `ascend950-tests/`：ML-KEM Ops12 + ML-DSA（aiv/cube/shard）+ SLH-DSA（SHAKE/SHA2），按 **CANN 9.1 / Ascend950PR** 改默认 SOC |
| **不是** | 第三方批处理树（`probe-f203-mlkem-batch-950` / `probe-f204-mldsa-batch-950`） |
| **源** | 自 `examples/stable/{ml-kem,ml-dsa,slh-dsa}` 复制（已剔 build/sim_log/npuchk）；**不回写** `examples/stable` |
| **默认 SOC** | `Ascend950PR_9599`（可用 `-v` / `SOC_VERSION` 覆盖） |
| **CANN** | 必须 `source scripts/ascend950/use-cann91.sh`（各 `run.sh` 已自动注入） |

## 目录

```text
probe-stable-ops-950/
├── README.md · STATUS.md · GATE_950.md   # 流程债门禁说明
│   （性能全表在上一级 [`../PERF-950PR-probe-stable-ops-lean.md`](../PERF-950PR-probe-stable-ops-lean.md)）
├── scripts/
│   ├── adapt_stable_for_950.py          # 幂等适配（已跑过）
│   ├── check_cross_launch_gm_950.py     # 跨 Host launch 标量 GM 静态扫描
│   ├── run-matrix-failfast.sh           # 矩阵；默认一错即停 + shard env
│   └── run-perf-lean-950pr.sh           # lean 性能；REQUIRE_VERIFY 默认开
├── ml-kem/   # 36 × run.sh（Ops12）
├── ml-dsa/   # 27 × run.sh（18 aiv/cube + 9 aiv-ntt-shard）
└── slh-dsa/  # 36 × run.sh（SHAKE+SHA2 × 6 params × 3 ops）
```

## 流程债门禁（本地可跑）

```bash
# 不需 NPU：跨 launch GM 静态扫描 + lint 模式
bash ascend950-tests/probe-stable-ops-950/scripts/run-matrix-failfast.sh lint
```

详见 [`GATE_950.md`](GATE_950.md)：G1 标量 GM、G2 failfast 假绿、G3 lean 跳过 verify。

## 真机（950PR）— **FAIL-FAST**

```bash
cd /path/to/ascendc
source scripts/ascend950/use-cann91.sh
export ASCEND_DEVICE_ID=0

bash ascend950-tests/probe-stable-ops-950/scripts/run-matrix-failfast.sh smoke
bash ascend950-tests/probe-stable-ops-950/scripts/run-matrix-failfast.sh kem-ops12   # 36
bash ascend950-tests/probe-stable-ops-950/scripts/run-matrix-failfast.sh dsa18       # 18
bash ascend950-tests/probe-stable-ops-950/scripts/run-matrix-failfast.sh dsa-shard9  # 9（强制 A_SHARD/POLY=1）
bash ascend950-tests/probe-stable-ops-950/scripts/run-matrix-failfast.sh slh36       # 36
# 或： bash .../run-matrix-failfast.sh all
```

日志：`probe-stable-ops-950/runs/failfast-<stamp>/`（`SUMMARY.md` + 每用例 `.log`）。

**硬规则**：发现第一个错误 → 停 → 全面改 → 再测。禁止傻等整矩阵跑完。`dsa-shard9` 必须带真实分片 env（禁止默认 `A_SHARD=0` 假绿）。

## 真机（950PR）— **满核重测**（`mc950`）

950PR 拓扑是 **28 AIC / 56 AIV**，**禁止**再套 910B3 的 N=40/20/35。

```bash
cd /path/to/ascendc
source scripts/ascend950/use-cann91.sh
export ASCEND_DEVICE_ID=0

# 可选：只看 job 表（108 条）不上板
LIST_ONLY=1 bash ascend950-tests/probe-stable-ops-950/scripts/run-perf-lean-950pr.sh mc950

# 真机重测：KEM/DSA/SLH 1-launch 满核（AIV56/Cube28）+ SLH SHARD+图 N=56
# 默认 SKIP_BUILD=0（cube Host cap 20→28 必须重编）；拒绝 40/20/35
bash ascend950-tests/probe-stable-ops-950/scripts/run-perf-lean-950pr.sh mc950
```

| 项 | 值 |
|----|----|
| mode | `mc950`（= `fullchip-only` + `slh-shard`） |
| `FULLCHIP_AIV_N` | **56** |
| `FULLCHIP_CUBE_N` | **28** |
| `SLH_SHARD_N` | **56** |
| 不含 | mi1（已测）；DSA shard N=16（设计宽，非满核）；PKE fullchip（Host 无 `MULTI_INST`，旧表 N=40/20 为假标） |
| 输出 | `probe-stable-ops-950/runs/perf-lean-<stamp>/` → 更新 [`../PERF-950PR-probe-stable-ops-lean.md`](../PERF-950PR-probe-stable-ops-lean.md) §2/§4/§7/§8 |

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
