# STATUS — probe-f204-mldsa-batch-950

> **路径**：`ascend950-tests/`。本地编用 `~/Ascend91`，真机仅 950。  
> **架构**：[`../STRUCTURE.md`](../STRUCTURE.md) · 姊妹 KEM STATUS

| 日期 | 结果 |
|------|------|
| 2026-11-02（上机复验） | 同机 rebind 后：Host max=**2.34**；`prepare-one sign65` **PREPARED**；`pqc.py test … B=8` **PASS**（≈2633 µs / ≈3038 ops/s）。14M `runtime.tar.gz` 整包 rsync 挂 → **1MiB SSH 分块**成功。**下一刀**：`run-correctness-950pr.sh dsa` / perf。 |
| 2026-11-02（glibc235） | **同 KEM**：Host 仅 `__isoc23_strtol`/`strtoul`@2.38；已用 `host_glibc235_rebind` 写入 `runtime.tar.gz`，max GLIBC=**2.34**。无完整 Host 源码重编路径。下一刀=HiDevLab 小 batch / correctness。 |
| 2026-11-02（分析+脚本） | 同 KEM：结构说明、关键源中文注释、correctness/perf 脚本就绪。**下一刀=950PR 28-core 实机**；glibc 2.38 vs 2.35 仍阻塞 Host 启动。 |
| 2026-11-02（950PR 再测） | 同机；探针树远端曾缺 `_common`（已补）与部分 `ML-DSA/*`（大包 rsync 经 SOCKS 不稳）。KEM 已证 Host **GLIBC_2.38** 硬阻塞，DSA Host 同包族，**未再硬撑完整矩阵**。 |
| 2026-11-02（HiDevLab） | prepare sign65 **PREPARED**；小 batch **FAILED**（GLIBC_2.38）。 |
| 2026-11-02 | Ascend91 ABI/prepare 绿；无卡 test FAILED。 |
| 2026-11-01 | 提取；910 SIM 红；950PR 设备 so 重编绿 |

## 阻塞与下一步

glibc 2.38 已用 Host rebind 解除；**950PR 小 batch sign65 B=8 已 PASS**。余下：完整 correctness/perf 矩阵。实机命令：

```bash
source /usr/local/Ascend/cann/set_env.sh
export ASCEND_DEVICE_ID=0
bash scripts/ascend950/run-correctness-950pr.sh dsa
bash scripts/ascend950/run-perf-950pr.sh dsa sign 65
# 拉回 runs/950pr-*
```

探针内：`bash run.sh correctness` · `bash run.sh perf sign 65`。
