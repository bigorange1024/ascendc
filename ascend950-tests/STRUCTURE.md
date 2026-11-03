# Ascend 950 批处理探针 — 架构说明（中文）

> 适用范围：`probe-f203-mlkem-batch-950/` · `probe-f204-mldsa-batch-950/`  
> 性质：第三方 Ascend-PQC **批处理高吞吐** 提取树；**不是**本仓 910 `examples/stable` 晋级路径。  
> 目标机：Ascend **950PR**，**28 AIC + 56 AIV**，CANN **9.1.0**。

---

## 1. 一句话定位

两个探针各自自包含：`pqc.py` 编排 → 从 `runtime.tar.gz` 解出 **预编译 Host ELF + `.so`** → Host 调 ACL 启动设备侧 AscendC 内核，对 **跨请求大 batch** 做吞吐测量；设备 `.so` 可在本机用 `~/Ascend91` 按 `build.json` **重编**，Host 主程序**无公开 CMake**（仅有 `.a` / 源码片段供对照）。

勿与本仓 MULTI_INST / `aiv-ntt-shard`（单用例多核分片）混读：此处是 **一次 API 调用吞 B 个独立请求**。

### 中文注释与格式（2026-11-03）

| 已补 | 说明 |
|------|------|
| 编排层 | `pqc.py` / `_common/{workflow,execute}.py` / `run.sh` / `scripts/ascend950/*` |
| Host 对照 | `mlkem_flow_runtime`、`mldsa_batch_runtime`、`mldsa_backend`（RunBatch/Keygen/execute_batch）、`mldsa_api.c`、benchmarks |
| 设备主路径 | `mldsa_flow`（Init/ProcessIndependent/Sign/Verify/… 分段注释）、`mlkem_encaps_main`、decaps decrypt/select、matrix/noise |
| 积木头文件 | `tiling` / `keccak_*` / `*_vf.hpp` / `dsa_*` / `mlkem_ntt*` 等角色说明文件头 |
| 构建脚本 | 各流程 `CMakeLists.txt` 折行 + 中文职责注释；`.clang-format`（LLVM，ColumnLimit 100） |

| 仍不逐行中文化 | 原因 |
|----------------|------|
| VF/keccak 内部循环体 | 算术指令密集；文件头 + 主入口分段已足够导航 |
| `mldsa_flow` 内每个辅助函数 | 已标关键阶段；其余保持英文原注释 |

阅读建议：本文件 → `_common` → Host runtime / `independent_batch` → 再下钻 VF。  
格式：C/C++ 以 `ascend950-tests/.clang-format` 为准；源码统一 LF。

---

## 2. 顶层布局

```text
ascend950-tests/
├── INDEX.md                 # 围栏规则与探针索引
├── STRUCTURE.md             # 本文件
├── probe-f203-mlkem-batch-950/
│   ├── pqc.py               # CLI 入口（转 _common/workflow）
│   ├── run.sh               # list/check/prepare/build-950/correctness/perf
│   ├── use-cann91.sh        # → scripts/ascend950/use-cann91.sh
│   ├── _common/
│   │   ├── workflow.py      # list/check/test/build 子命令
│   │   └── execute.py       # 解 runtime、设 env、跑 Host、解析计时
│   └── ML-KEM/
│       ├── common/
│       │   ├── runtime.json     # 9 组 case：binary / libraries / PQC_* env
│       │   ├── runtime.tar.gz   # 预编译 Host + 全部依赖 .so
│       │   └── src/core/        # 可重编设备组件（encnoise 等）
│       ├── keygen/ · encaps/ · decaps/
│       │   ├── params.json      # 默认 batch / warmups / iterations
│       │   ├── build.json       # 设备组件 CMake 路径与 target
│       │   ├── test.py          # → workflow.test_main
│       │   ├── results.{csv,json}  # 上游参考性能（非本机验收）
│       │   └── src/             # 设备内核（部分含 host 源/静态库）
│       └── README.md
└── probe-f204-mldsa-batch-950/  # 同构，树名为 ML-DSA/
```

辅助脚本：`scripts/ascend950/`（`use-cann91` · 本地/HiDevLab 冒烟 · **correctness/perf**）。

归档只读源：`thirdparty/ascend950-pqc-batch/`（gitignore）。

---

## 3. 调用链（端到端）

```text
用户
  └─ bash run.sh … / python3 pqc.py test|build|check|list
       └─ _common/workflow.py
            ├─ check：校验 params ↔ runtime.json ↔ tar 成员 ↔ CMakeLists
            ├─ build：按 build.json cmake 重编设备 .so（不改 Host ELF）
            └─ test → _common/execute.py
                 1. 读 runtime.json 选 case
                 2. 从 runtime.tar.gz 抽出 binary + libraries → <out>/lib/
                 3. 注入 case.environment + PQC_BENCH_{BATCH,WARMUPS,ITERATIONS}
                 4. KEM：LD_PRELOAD tune/encnoise .so（覆盖同名符号）
                 5. --prepare-only → 写 run.json status=PREPARED 后退出
                 6. 否则 exec Host ELF；解析 stdout `sample,…` 或 stderr KeyGen 计时
                 7. 写 run.json：PASS/FAILED、mean_host_api_us、ops_s
```

`run.json` 中 `ops_s = batch * 1e6 / mean_host_api_us`（Host 完整 API，含打包/H2D/计算/同步/擦除）。

---

## 4. `runtime.tar.gz` 布局（重要）

| 族 | 典型 binary | libraries 前缀 |
|----|-------------|----------------|
| ML-KEM KeyGen/Encaps | `base/kem/bin/pqc_mlkem_npu_throughput_benchmark` | `base/kem/lib` + `components/core|encaps/lib` |
| ML-KEM Decaps | `components/host/bin/pqc_mlkem_npu_throughput_benchmark` | `base/kem/lib` + `components/decaps/lib` |
| ML-DSA KeyGen | `base/keygen/bin/pqc_mldsa_npu_batch_benchmark` | `base/keygen/lib` + secret_sampling/matrix |
| ML-DSA Sign/Verify | `components/host/bin/pqc_mldsa_npu_throughput_benchmark` | `base/sign|sign44|verify/lib` + components |

解压后 Host 靠 `LD_LIBRARY_PATH=<out>/lib` 找 `.so`；KEM 另用 `LD_PRELOAD` 强制优先 `libpqc_mlkem_tune_npu.so` / `libpqc_mlkem_encnoise_npu.so`（与本地 `build-950` 产物同名时可替换）。

**无源码的预编译物**：Host 吞吐 ELF、多数 `base/*/lib/*.so`、`libascend_pqc_{mlkem,mldsa}_npu.a`。可读源集中在：

- 设备：`*/src/**/kernels/*.cpp` · `include/pqc/*tiling*.hpp`
- Host 对照：`ML-KEM/decaps/src/host/mlkem_flow_runtime.cpp`；`ML-DSA/common/src/host/`（含 `tests/*benchmark.cpp`、`src/npu/*`、portable 参考实现）——**`pqc.py build` 不编 Host**，重链需上游完整工程。

---

## 5. Batch / AI Core 映射（950PR · 28 AIC）

上游技术说明（`thirdparty/.../docs/技术说明.pdf`）与 Host 实现一致要点：

| 符号 | 含义 |
|------|------|
| **B**（`PQC_BENCH_BATCH` / `params.json`） | 一次 Host API 的请求数。KEM 默认 **3584**；DSA Sign/Verify 默认 **4096**；DSA KeyGen 默认 **3584** |
| **blocks** | ACL launch 的 block 数；Host：`blocks = min(B, AIV核数)`，可用 env 覆盖 |
| **AIV 核数** | `aclrtGetDeviceInfo(..., ACL_DEV_ATTR_VECTOR_CORE_NUM)` → KEM `State.cores` / DSA `physicalAivs_`（950PR 期望 **56**） |
| **AIC 组** | 混合 Cube：`groups ≈ min(max(1, AIV/2), …)` → 满配约 **28**（与 28 AIC 对齐） |
| **S / M** | 组内 SHAKE 流宽（常 64）、Cube 行块；由 tiling / `PQC_MLDSA_LANES` 等固定，不随 B 线性放大 |

设备侧（Encaps 主核示例 `mlkem_encaps_main.cpp`）：

1. `GetBlockIdx()` → `requestBlock`；若 `≥ tiling.batch` 则直接 return。  
2. 按 tile 步进：`tile = requestBlock * tileRequests; tile < batch; tile += tiling.blocks * tileRequests`。  
3. 每个 request 用 `InputStride`/`OutputStride` 从 GM 取独立公私钥/密文条带。  
4. tiling ABI：`PqcMlkemFlowTiling { parameterSet, operation, batch, blocks }`（16 字节）。

DSA 批运行时（`mldsa_batch_runtime.cpp`）launch 常用 `physicalAivs_` 作 blockDim；矩阵/Cube 子任务再按 `physicalAivs_/2` 开 AIC 组。

`runtime.json` 中与并行相关的典型 env（勿与本仓 shard 宏混淆）：

- `PQC_MLDSA_FLOW_WORKERS=16` — Host 侧流水工人数  
- `PQC_MLDSA_LANES=8`（KEM 共用表）/ `32`（DSA）— 向量 lane 配置  
- `PQC_MLKEM_MATRIX_BATCH` / `PQC_MLDSA_BATCH_*` — 批路径开关  

**28-core 实机含义**：设备自动探测满核；脚本侧用默认大 B 测吞吐，并用小 B（如 8/56/112）做正确性与缩放曲线。一般**不必**手工设核数，除非用 env 压 `blocks` 做对照。

---

## 6. 正确性语义（框架已有）

| 层级 | 行为 |
|------|------|
| Host 基准（ELF 内） | 用 **portable 参考**（`portable/` 或内嵌）生成期望；Sign **逐字节相等**；Verify 正负例隔离；失败则进程非 0 |
| `execute.py` | `returncode==0` 且解析到的 `samples_us` 条数 == `--iterations` → `PASS` |
| 本仓脚本 `run-correctness-950pr.sh` | 小 batch + 少 iteration 调 `pqc.py test`，汇总 `run.json` |

**没有**单独的外部 golden bin 对拍；正确性 = Host 内参考交叉 + execute 计时完整性。

---

## 7. 性能语义

- 计时：**完整 Host API** 墙钟（微秒），不是单纯 kernel cycle。  
- 上报：`run.json` 的 `mean_host_api_us` / `ops_s`；上游 `results.json` 仅为参考快照。  
- 本仓 `run-perf-950pr.sh`：对选定 flow×parameter 扫 batch 列表，产出 **csv / json / md**，便于从 950PR 拉回。  
- **默认 / `suite` / `suite-all`** = 全算子（KEM 9 + DSA 9 × 默认 batch）；用户要求「全部算子都要测性能」。  
- **`suite-smoke` / `suite-mid`** = 旧窄扫（encaps768+sign65+verify65），仅快速检查，**不可**替代全算子验收。

---

## 8. 编译与环境

| 动作 | 要求 |
|------|------|
| check / prepare | 不需 NPU；须能解 tar、写 runs/ |
| build-950 | `source scripts/ascend950/use-cann91.sh`（`~/Ascend91`）；`SOC=Ascend950PR_*`；`RUN_MODE=npu` |
| 真机 test | Ascend 950 + CANN 9.1 + **glibc ≥2.34**（Host 经 glibc235 rebind 后；22.04/2.35 OK） |
| 禁止 | 用 910 `run.sh -r cpu\|sim\|npu` 或默认 `~/Ascend/cann` 9.0 标绿 |

---

## 9. 已知阻塞（实机）

1. **glibc（已解）**：预编译 Host 曾需 **GLIBC_2.38**（`__isoc23_strtol`）；设备 `.so` 仅到 2.34。现用 `scripts/ascend950/host_glibc235_rebind.py` / `patch-runtime-glibc235.sh` 重绑 Host ELF（→ `strtol@GLIBC_2.2.5`，VERNEED `2.38→2.34`），`execute.py` 解包后自动再绑。完整 Host 源码重编仍需上游 CMake。  
2. Cloud/WSL 无 `/dev/davinci*` → Host 在 ACL 初始化失败（非 ABI）。  
3. Host 无公开可重链 CMake（仅 `.a` / 对照源；`.a` 内 `.o` 亦含 `__isoc23_*`，不能在 22.04 上直接重链）。

下一刀：950PR READY 后跑 `bash scripts/ascend950/run-perf-950pr.sh suite-all`，拉回 `runs/950pr-perf-suite-all-*` 与探针 `runs/950pr-perf-*`，写回 PERF 主表。

---

## 10. 与 910 隔离清单

- 不复制进 `examples/stable|incubating`、`graph-tests/`、`ascendc-tests/`、`library/`。  
- 不把本树 `RUN_MODE=sim` / `Ascend910B4` 试编当验收。  
- 并行工作流勿改 ML-DSA stable `aiv-ntt-shard`（另一 Agent）。
