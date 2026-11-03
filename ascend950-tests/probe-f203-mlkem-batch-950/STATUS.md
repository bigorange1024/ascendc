# STATUS — probe-f203-mlkem-batch-950

> **路径**：`ascend950-tests/`（与 910 交付树隔离）。本地编用 `~/Ascend91`，真机仅 950。  
> **架构**：[`../STRUCTURE.md`](../STRUCTURE.md)

| 日期 | 结果 |
|------|------|
| 2026-11-03（批处理注释补缺） | 用户抽查确认：先前「关键源中文注释」**覆盖不足**（编排/`encaps_main`/flow_runtime 有，矩阵/噪声/Decaps/DSA flow 等入口多无）。本轮补文件头+入口注释：`mlkem_matrix_batch` / `mlkem_encaps_noise_cube` / `mlkem_decaps_{decrypt,select}` 等。底层 keccak/VF 辅助头仍以英文/稀疏注释为主，未逐行翻译。 |
| 2026-11-02（suite-all 写回） | READY=`100.107.12.124` · `suite-all` stamp `20261102-101604`：**KEM 72/72 PASS**（keygen/encaps/decaps × 512/768/1024 × 8 batch）。峰值摘录：KeyGen512 **2.023e6** @3584 · Encaps768 **1.612e6** @3584 · Decaps512 **1.596e6** @3584。全表见 [`../PERF-950PR-2026-11-02.md`](../PERF-950PR-2026-11-02.md)；artifacts `/opt/cursor/artifacts/hidevlab-950pr-perf-suite-all-20261102-101604/`。vs 第三方同 batch 比率 ≈0.96–1.07。 |
| 2026-11-02（全算子 perf 工具） | 用户：「全部算子都要测性能」。`run-perf-950pr.sh` 默认/`suite-all` 扩为 KEM keygen/encaps/decaps×512/768/1024 + DSA×44/65/87；旧窄扫改名 `suite-smoke`/`suite-mid`。 |
| 2026-11-02（矩阵写回） | HiDevLab `100.107.12.124` · stamp corr=`20261102-090013` / perf=`20261102-090700`：correctness **KEM 18/18**；perf **窄扫** Encaps768 **8/8**（非全算子）。**B=8**：373.6 µs / 2.141×10⁴ ops/s；**峰值**：**1.605×10⁶ ops/s** @ B=3584（2233 µs）。耐久表：[`../PERF-950PR-2026-11-02.md`](../PERF-950PR-2026-11-02.md)。 |
| 2026-11-02（上机复验） | HiDevLab `100.107.12.124` **CONNECT_OK**；Host max GLIBC=**2.34**（无 2.38）；`prepare-one encaps768` **PREPARED**；`pqc.py test … B=8` **PASS**（≈1800 µs / ≈4444 ops/s）。证据：`/opt/cursor/artifacts/hidevlab-950-rebind-*.log`。**下一刀**：`run-correctness-950pr.sh kem` / perf 矩阵。 |
| 2026-11-02（glibc235） | **可**：不必卡 glibc 2.38。根因仅 Host ELF 的 `__isoc23_strtol@GLIBC_2.38`（设备 `.so` 最高 2.34）。**未**从源码重编 Host（无完整 CMake；`.a` 内 `.o` 已带该符号）。落地：`scripts/ascend950/host_glibc235_rebind.py` + `patch-runtime-glibc235.sh` 将符号重绑到 `strtol@GLIBC_2.2.5`、VERNEED `2.38→2.34`；已写入两探针 `runtime.tar.gz`；`execute.py` 解包后自动再绑。本地 `objdump -T` max=**GLIBC_2.34**，loader 越过 glibc（无卡则 ACL/参数错）。**下一刀**：HiDevLab 22.04 上 `run-correctness` / 小 batch。 |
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
| HiDevLab 小 batch（旧 Host） | FAILED（glibc 2.38 vs 2.35） |
| HiDevLab 小 batch（rebind 后） | **PASS** encaps768 B=8 |
| HiDevLab 正确性矩阵 | **KEM 18/18 PASS**（stamp `20261102-090013`） |
| HiDevLab perf 窄扫（encaps768） | **8/8 PASS**（非 suite-all）；峰值 **1.605e6 ops/s** @ B=3584；B=8 **373.6 µs** |
| HiDevLab perf suite-all（KEM 9 算子 × batch） | **72/72 PASS** · stamp `20261102-101604` |
| 本轮：`STRUCTURE.md` + 注释 + correctness/perf 脚本 + dry-run/prepare-only | 绿（无 NPU 性能声称） |

## 关键性能写回（Encaps 768 · W=3/I=10 · 2026-11-02）

| batch | mean_host_api_us | ops/s |
|------:|-----------------:|------:|
| 8 | 373.6 | 2.141×10⁴ |
| 56 | 429.4 | 1.304×10⁵ |
| 896 | 835.8 | 1.072×10⁶ |
| **3584**（峰值） | 2232.5 | **1.605×10⁶** |

完整 8 点见 artifacts `perf-suite-all.csv` / [`../PERF-950PR-2026-11-02.md`](../PERF-950PR-2026-11-02.md)。

## 阻塞

1. ~~**glibc 2.38**~~：已用 Host ELF rebind；**950PR 小 batch + 全矩阵已 PASS**。若回滚旧 `runtime.tar.gz`，跑 `bash scripts/ascend950/patch-runtime-glibc235.sh` 或依赖 `execute.py` 自动绑。  
2. Cloud/WSL 无 950 卡（本仓日常开发）。  
3. Host 仍无公开 CMake 全量重链（对照源 + `.a` 不足以在 22.04 干净重编）。  
4. 大包 rsync 经 SOCKS 不稳（DSA `runtime.tar.gz` 宜分块 SSH）。

## 下一步

正确性 **36/36** + suite-all **144/144** 已绿。**勿**把 950 数填进 910 by-route。机时可关机；复测：

```bash
source /usr/local/Ascend/cann/set_env.sh
export ASCEND_DEVICE_ID=0
bash scripts/ascend950/run-perf-950pr.sh suite-all
```
