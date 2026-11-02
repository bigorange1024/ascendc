# STATUS — probe-f204-mldsa-batch-950

> **路径**：`ascend950-tests/`。本地编用 `~/Ascend91`，真机仅 950。  
> **架构**：[`../STRUCTURE.md`](../STRUCTURE.md) · 姊妹 KEM STATUS

| 日期 | 结果 |
|------|------|
| 2026-11-02（矩阵写回） | 同机 · stamp corr=`20261102-090013` / perf=`20261102-090700`：correctness **DSA 18/18**；perf Sign65 **8/8**、Verify65 **8/8**。Sign65 **B=8** 766.4 µs / 1.044×10⁴ · 峰值 **1.710×10⁵ ops/s** @ B=4096；Verify65 **B=8** 243.6 µs / 3.284×10⁴ · 峰值 **5.811×10⁵ ops/s** @ B=1792。耐久表：[`../PERF-950PR-2026-11-02.md`](../PERF-950PR-2026-11-02.md)。机时：**可关机**。 |
| 2026-11-02（上机复验） | 同机 rebind 后：Host max=**2.34**；`prepare-one sign65` **PREPARED**；`pqc.py test … B=8` **PASS**（≈2633 µs / ≈3038 ops/s）。14M `runtime.tar.gz` 整包 rsync 挂 → **1MiB SSH 分块**成功。**下一刀**：`run-correctness-950pr.sh dsa` / perf。 |
| 2026-11-02（glibc235） | **同 KEM**：Host 仅 `__isoc23_strtol`/`strtoul`@2.38；已用 `host_glibc235_rebind` 写入 `runtime.tar.gz`，max GLIBC=**2.34**。无完整 Host 源码重编路径。下一刀=HiDevLab 小 batch / correctness。 |
| 2026-11-02（分析+脚本） | 同 KEM：结构说明、关键源中文注释、correctness/perf 脚本就绪。**下一刀=950PR 28-core 实机**；glibc 2.38 vs 2.35 仍阻塞 Host 启动。 |
| 2026-11-02（950PR 再测） | 同机；探针树远端曾缺 `_common`（已补）与部分 `ML-DSA/*`（大包 rsync 经 SOCKS 不稳）。KEM 已证 Host **GLIBC_2.38** 硬阻塞，DSA Host 同包族，**未再硬撑完整矩阵**。 |
| 2026-11-02（HiDevLab） | prepare sign65 **PREPARED**；小 batch **FAILED**（GLIBC_2.38）。 |
| 2026-11-02 | Ascend91 ABI/prepare 绿；无卡 test FAILED。 |
| 2026-11-01 | 提取；910 SIM 红；950PR 设备 so 重编绿 |

## 关键性能写回（Sign/Verify 65 · W=3/I=10 · 2026-11-02）

| 算子 | B=8 µs / ops/s | 峰值 ops/s @ batch |
|------|----------------|--------------------|
| Sign 65 | 766.4 / 1.044×10⁴ | **1.710×10⁵** @ B=4096（23950 µs） |
| Verify 65 | 243.6 / 3.284×10⁴ | **5.811×10⁵** @ B=1792（3084 µs） |

完整扫点见 artifacts `perf-suite-all.csv` / [`../PERF-950PR-2026-11-02.md`](../PERF-950PR-2026-11-02.md)。

## 阻塞与下一步

glibc 2.38 已用 Host rebind 解除；**小 batch + 全矩阵已 PASS**（correctness 18/18；suite sign/verify 各 8/8）。关键数字已写回。**机时建议：可以关机**。可选再开：扩扫其它参数组（**勿**填 910 by-route）。复跑：

```bash
source /usr/local/Ascend/cann/set_env.sh
export ASCEND_DEVICE_ID=0
bash scripts/ascend950/run-correctness-950pr.sh dsa
bash scripts/ascend950/run-perf-950pr.sh dsa sign 65
```
