# STATUS — probe-f203-mlkem-batch-950

> **路径**：`ascend950-tests/`（与 910 交付树隔离）。本地编用 `~/Ascend91`，真机仅 950。  
> **架构**：[`../STRUCTURE.md`](../STRUCTURE.md)

| 日期 | 结果 |
|------|------|
| 2026-11-02（分析+脚本） | 完成结构说明、关键源中文注释、`run-correctness-950pr` / `run-perf-950pr`；本地 check/prepare/dry-run 冒烟。**下一刀=950PR 28-core 实机**（仍受 Host **glibc≥2.38** vs 部分镜像 2.35 阻塞）。 |
| 2026-11-02（950PR 再测） | READY=`100.107.12.124`/`hidevlab-npu` CONNECT_OK；Ascend950PR Health OK；Ubuntu **22.04 glibc 2.35**；`prepare-one encaps768` **PREPARED**；`pqc.py test`/`ldd` **FAILED**：`GLIBC_2.38` / `__isoc23_strtol`。未进 NPU。无 docker。 |
| 2026-11-02（HiDevLab 真机） | READY=`hidevlab-npu`/`100.107.12.124`；`HIDEVLAB_HOST=IP` → **CONNECT_OK**。`prepare-one encaps 768` **PREPARED**。小 batch `pqc.py test` **FAILED**：Host 需 **GLIBC_2.38**，盒子 Ubuntu **22.04 / glibc 2.35**。未进 ACL/NPU。 |
| 2026-11-02 | 本机 `~/Ascend91` ABI 绿；prepare 绿；无卡 test FAILED（非 ABI）。 |
| 2026-11-01 | 自 thirdparty 提取；910B SIM 重编红；Ascend950PR_9599 设备 so 重编绿 |

## 已验证（摘要）

| 步骤 | 结果 |
|------|------|
| list / check / prepare | 9/9 路径与 PREPARED |
| build-950 encaps/main @ Ascend91 | 绿 → `libpqc_mlkem_tune_npu.so` |
| Host @ 9.1 无卡执行 | FAILED（无 davinci；非缺符） |
| HiDevLab 小 batch | FAILED（glibc 2.38 vs 2.35） |
| 本轮：`STRUCTURE.md` + 注释 + correctness/perf 脚本 + dry-run/prepare-only | 绿（无 NPU 性能声称） |

## 阻塞

1. **glibc**：预编译 Host 需 ≥2.38；部分 950 DevEnv 为 2.35。  
2. Cloud/WSL 无 950 卡。  
3. Host 无公开 CMake 重链（仅 `.a` / 对照源）。

## 下一步（950PR · 28 AI cores）

环境具备（CANN 9.1 + glibc OK）后：

```bash
source /usr/local/Ascend/cann/set_env.sh   # 实机路径为准
export ASCEND_DEVICE_ID=0
# sync 本树后：
bash scripts/ascend950/run-correctness-950pr.sh kem
bash scripts/ascend950/run-perf-950pr.sh kem encaps 768
# 或 suite（含 DSA）：bash scripts/ascend950/run-perf-950pr.sh suite
# 拉回：ascend950-tests/probe-f203-*/runs/950pr-{correctness,perf}-*
```

探针内等价：`bash run.sh correctness` · `bash run.sh perf encaps 768`。
