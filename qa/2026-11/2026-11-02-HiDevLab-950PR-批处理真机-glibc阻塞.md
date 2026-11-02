# 2026-11-02 · HiDevLab 950PR 批处理真机（glibc 阻塞复验）

**机**：`ts_ip=100.107.12.124` · `hidevlab-npu` · Ascend950PR Health OK · CANN 9.1.0  
**OS**：Ubuntu 22.04.5 · **glibc 2.35**（无 docker/podman）  
**同步**：禁止 git pull；rsync 经 SOCKS 对大包不稳；已 lean 同步 KEM 探针 + `scripts/ascend950`；DSA `_common` 经 SSH base64 补齐。

## 结果

| 项 | 结果 |
|----|------|
| 连通 | `HIDEVLAB_HOST=100.107.12.124` CONNECT_OK（hostname 不稳时用 IP） |
| KEM `prepare-one encaps 768` | **PREPARED** |
| KEM Host `ldd` / `pqc.py test B=8` | **FAILED** · `GLIBC_2.38` not found · `__isoc23_strtol` |
| NPU 正确性/性能矩阵 | **未跑**（Host 起不来） |
| DSA 完整矩阵 | **未跑**（同 Host glibc；远端大树同步不完整） |

证据：`/opt/cursor/artifacts/hidevlab-950-kem-direct-*.log` · `hidevlab-950-connect-20261102b.log`

## 结论

**不是**编排/`pqc.py`/设备 `.so` 问题；预编译 Host 与当前 DevEnv glibc 不匹配。  
解阻：换 **Ubuntu ≥24.04 / glibc≥2.38** 镜像，或上游发 **22.04 重编** Host ELF + `.a`。

## 续：Host ELF rebind（同日后半）

| 项 | 结论 |
|----|------|
| 根因收窄 | Host ELF **仅** `__isoc23_strtol`/`strtoul`@**GLIBC_2.38**；设备 `.so` max **2.34** |
| 源码重编 | **不可快速做**：无完整 Host CMake；`.a` 内 `.o` 已带 `__isoc23_*`，22.04 上不能只 relink |
| 落地 | `scripts/ascend950/host_glibc235_rebind.py` + `patch-runtime-glibc235.sh`；两探针 `runtime.tar.gz` 已写回；`execute.py` 解包后自动再绑 |
| 本地验 | `objdump -T` max=**GLIBC_2.34**，`strtol@GLIBC_2.2.5`；loader **无** 2.38 报错（无卡则 ACL/参数错） |
| 远端 | HiDevLab ping glibc 2.35 OK；大包 rsync 仍不稳，**未**完成 22.04 上 Host 冒烟 |
| 提交 | `ca670c3e` → `main` |

**下一刀（用户）**：lean 同步已 patch 的 `runtime.tar.gz` + `scripts/ascend950/*glibc235*` 到盒子，再 `bash run.sh prepare-one encaps 768` → 小 batch `pqc.py test`（期望越过 glibc，进入 ACL/NPU）。

## 续：HiDevLab 复验（同日 · rebind 上机）

| 项 | 结果 |
|----|------|
| 连通 | `HIDEVLAB_HOST=100.107.12.124` **CONNECT_OK**（≤2 次）；Ascend950PR Health OK；CANN 9.1；glibc **2.35** |
| 同步 | KEM `runtime.tar.gz` rsync OK（sha 对齐）；DSA 14M 整包 SOCKS rsync **挂死** → **1MiB SSH 分块**合并成功（sha 对齐）；`scripts/ascend950` + `execute.py` 已齐 |
| Host glibc | prepare 后 `objdump -T` max=**GLIBC_2.34**；`strtol@GLIBC_2.2.5`；**无** `__isoc23_*` / **无** `GLIBC_2.38`；`ldd` 清 |
| KEM encaps 768 B=8 | **PASS** · `mean_host_api_us≈1800` · `ops_s≈4444` · 出目录 `/tmp/kem-encaps-950-rebind-20261102T081005Z` |
| DSA sign 65 B=8 | **PASS** · `mean_host_api_us≈2633` · `ops_s≈3038` · `/tmp/dsa-sign-950-rebind-20261102T082634Z` |

证据：`/opt/cursor/artifacts/hidevlab-950-rebind-*.log` · `hidevlab-950-rebind-summaries.json`

**结论**：Host glibc235 rebind 在 22.04/2.35 **实机越过 loader**，且小 batch 已进 NPU 并 **PASS**。下一刀=`run-correctness-950pr.sh` / `run-perf-950pr.sh` 矩阵（勿默认整树大包 rsync；DSA runtime 优先分块）。

## 续：正确性 + 性能全矩阵（同日 · 「继续跑」）

| 项 | 结果 |
|----|------|
| 连通 / NPU | `HIDEVLAB_HOST=100.107.12.124` CONNECT_OK（≤2）；Ascend950PR Health OK；测后 **无进程**、未 keepalive |
| sync | lean：`scripts/ascend950` + 两探针 `_common`/`pqc.py`/`run.sh`；`runtime.tar.gz` sha 已与本机对齐（未整树大包） |
| 正确性 | `bash scripts/ascend950/run-correctness-950pr.sh all` → **36/36 PASS**（fail=0；ts=`20261102-090013`） |
| 性能 suite | `bash scripts/ascend950/run-perf-950pr.sh suite` → **24/24 PASS**（fail=0；ts=`20261102-090700`；W=3/I=10） |
| 脚本 | `run-correctness-950pr.sh` 改为单 case 失败继续扫（与 perf 一致） |

### 性能要点（mean_host_api_us / ops/s）

| 算子 | B=8 | 峰值 |
|------|-----|------|
| KEM Encaps 768 | 373.6 µs / 2.14e4 | **1.605e6 ops/s** @ B=3584（2233 µs） |
| DSA Sign 65 | 766.4 µs / 1.04e4 | **1.710e5 ops/s** @ B=4096（23950 µs） |
| DSA Verify 65 | 243.6 µs / 3.28e4 | **5.811e5 ops/s** @ B=1792（3084 µs） |

产物：

- `/opt/cursor/artifacts/hidevlab-950pr-correctness-20261102-090013/`（含 `correctness-all.{csv,json,md}`）
- `/opt/cursor/artifacts/hidevlab-950pr-perf-20261102-090700/`（含 `perf-suite-all.*` + 分 sweep csv/md）
- 摘要：`/opt/cursor/artifacts/hidevlab-950pr-matrix-summary-zh.md`
- 本地镜像（`runs/` gitignore）：`ascend950-tests/probe-*/runs/950pr-{correctness,perf}-*`

**阻塞**：无（glibc / 连通 / 矩阵均绿）。

## 续：性能写回 + 机时（同日 · 「拉回产物 / 还用不用服务器」）

| 项 | 结论 |
|----|------|
| 本地产物 | `/opt/cursor/artifacts/hidevlab-950pr-{correctness,perf}-20261102-*` + `hidevlab-950pr-matrix-summary-zh.md` **齐**（SUMMARY/csv/json/md）；**未**再 SSH 拉包 |
| 耐久写回 | 两探针 `STATUS.md` 峰值表；[`ascend950-tests/PERF-950PR-2026-11-02.md`](../../ascend950-tests/PERF-950PR-2026-11-02.md)；[`ascend950-tests/INDEX.md`](../../ascend950-tests/INDEX.md) 矩阵快照 |
| 910 by-route | **未**填入 910 表；仅在 by-route「平台铁律」加 **950 外链指针**（防污染） |
| **服务器** | **可以关机**。再开仅当：扩扫 keygen/decaps/其它参数、复测、换镜像 |

### 主表（再贴 · 便于检索）

| 算子 | B=8 | 峰值 |
|------|-----|------|
| KEM Encaps 768 | 373.6 µs / 2.14e4 ops/s | **1.605e6** @ B=3584 |
| DSA Sign 65 | 766.4 µs / 1.04e4 ops/s | **1.710e5** @ B=4096 |
| DSA Verify 65 | 243.6 µs / 3.28e4 ops/s | **5.811e5** @ B=1792 |

## 续：全算子 perf 覆盖（同日 · 「全部算子都要测性能」）

| 项 | 结论 |
|----|------|
| 用户意图 | **全部** param×op 都要测性能；旧 `suite`（encaps768+sign65+verify65）**不够** |
| 脚本 | `run-perf-950pr.sh`：默认/`suite`/`suite-all` = KEM×3×3 + DSA×3×3 × 默认 batch（DRY_RUN **144** 点）；旧窄扫 → `suite-smoke`/`suite-mid`（24 点） |
| 汇总 | suite-all 写 `ascend950-tests/runs/950pr-perf-suite-all-<ts>/perf-suite-all.*` |
| 文档 | PERF / INDEX / STATUS / HANDOFF / scripts README 标明：窄扫 **不完整**；全算子才算验收 |
| 连通 | 曾 offline；用户重新 READY 后已跑（见下节） |
| 下一刀（当时） | READY → suite-all → 写 PERF 18 行主表 → **已完成** |

## 续：suite-all 全算子性能（同日 · READY 再开）

| 项 | 结果 |
|----|------|
| READY | `ts_ip=100.107.12.124` · `ts_hostname=hidevlab-npu` · boot `2026-11-02T10:11:12+00:00` |
| 连通 | ≤2 探活 **CONNECT_OK**；Ascend**950PR** Health OK · CANN **9.1** · glibc 2.35 · Host rebind max **GLIBC_2.34** 仍在 |
| sync | lean：`scripts/ascend950`（含 suite-all）+ 两探针；**无**远端 `git pull` |
| 作业 | 远端 nohup + `/workspace/user_data/.agent_heartbeat`（45s）；**未**挂 `agent_link_keepalive` |
| 命令 | `bash scripts/ascend950/run-perf-950pr.sh suite-all` · W=3 / I=10 |
| 结果 | **144/144 PASS** · fail=0 · stamp `20261102-101604` · 墙钟 10:16→10:34 UTC（≈18 min） |
| 写回 | [`PERF-950PR-2026-11-02.md`](../../ascend950-tests/PERF-950PR-2026-11-02.md) 18 行主表；INDEX / 两 STATUS / HANDOFF |
| artifacts | `/opt/cursor/artifacts/hidevlab-950pr-perf-suite-all-20261102-101604/` · 摘要 `hidevlab-950pr-suite-all-summary-zh.md` |
| vs 第三方 | 同 batch vs `thirdparty/.../results.csv` 比率约 **0.96–1.07**（中位≈1.00） |
| vs 窄扫 | encaps768/sign65/verify65 B=8 偏差 **&lt;1%** |
| **服务器** | 全算子 perf **已齐** → **可以关机** |

峰值摘录：Encaps768 **1.612e6**@3584 · Sign65 **1.715e5**@1792（B4096 **1.708e5**）· Verify65 **5.832e5**@1792 · KeyGen512 **2.023e6**@3584 · DSA KeyGen44 **1.102e6**@3584。

## 续：950PR vs cuPQC@H100 对照表（同日 · 文档）

| 项 | 结论 |
|----|------|
| 耐久文 | [`ascend950-tests/COMPARE-950PR-vs-cuPQC-H100.md`](../../ascend950-tests/COMPARE-950PR-vs-cuPQC-H100.md) |
| 950 列 | **suite-all** `20261102-101604` 默认大 batch：Encaps768 **1.612e6**@3584 · Sign65 **1.708e5**@4096 · Verify65 **5.393e5**@4096（与 PERF 同源；峰值 Sign/Verify 在 B=1792） |
| Ascend ×8 | **仅 950PR 侧**：一台服务器 **8× NPU** 线性估算（未测整机；标 caveats） |
| cuPQC@H100 | **1× H100** · 主分母 = **Product 官方页** https://developer.nvidia.com/cupqc（抓取 2026-11-02）：KEM-768 13.5/9.0/8.5M · DSA-65 6.5/0.6/5.0M |
| 比率为何曾有「两版」 | NVIDIA Blog ≠ Product 现文；按用户口径 **官网 Product 更权威** → 主表用 Product |
| 主表为何曾只 3 行 | 初版跟着窄扫 Encaps/Sign/Verify；Product 实际公布 **6 算子** → 已扩表 |
| 单卡相对吞吐（950×1 ÷ H100） | KeyGen768/Encaps/Decaps ≈ **0.11 / 0.18 / 0.13**；KeyGen65/Sign/Verify ≈ **0.11 / 0.28 / 0.11** |
| 整机估算相对吞吐（950×8估 ÷ H100） | ≈ **0.84 / 1.43 / 1.03** · **0.88 / 2.28 / 0.86** |
| 索引 | INDEX / PERF / HANDOFF / 本纪要指针已链 |
| 口径 | H100 公开数按 **1× GPU** 引用；Ascend 侧另做 ×8 整机估算 |

## 续：核实 cuPQC@H100 **测量条件**（同日 · 用户再纠）

用户澄清：要核实的是 **H100 数字在什么算力条件下测的**，不是猜「单卡满算力还是 N 卡满算力」。

| 条件 | 核实结果 | 来源 |
|------|----------|------|
| GPU 数 | **1×**（*single* / *On H100*） | [Blog](https://developer.nvidia.com/blog/introducing-nvidia-cupqc-for-gpu-accelerated-post-quantum-cryptography/) · [Product](https://developer.nvidia.com/cupqc) |
| SXM vs PCIe | Blog ML-KEM / Conf. PDF：**H100 SXM5**；Product 仅写 H100 | 同上 + [Conf. PDF](https://na.eventscloud.com/file_uploads/933c1330805e495bea66a4e4b9e1d559_Day2-1620-NVIDIAAcceleratingPQCwithGPUs.pdf) |
| 参数 | ML-KEM-768 · ML-DSA-65 | 三源 |
| 吞吐定义 | ops/s（keygen/encaps/…/sign/verify per second） | 三源 |
| per-GPU vs 多卡合计 | **per-GPU** | 无 multi-GPU 措辞 |
| Batch | Blog/Product：**未写**；Conf. PDF：**KEM B=1 000 000** · **DSA B=100 000** | Conf. PDF 脚注 |
| Full SM / 「整卡吃满」/ streams | **来源未声明** → 先前「整卡算力吃满」**撤回** | — |
| 计时边界 / warmups | **未与本仓 Host API 对齐说明** | Conf. 写 Amortized GPU Time |

**裁定**：先前「**1× H100**」成立；先前「**整卡算力吃满**」不成立。COMPARE §2.3 已写入；比率标条件比率。suite-all agent 仍可能 RUNNING，但不影响 H100 引用数字。

## 续：PERF / COMPARE 自测数对齐（同日）

用户指出两份新表「自己测的数据对不齐」：PERF 峰值主表已是 suite-all `20261102-101604`，COMPARE 主栏仍挂窄扫 `090700`（1.605 / 1.710 / 5.374）。

| 项 | 处理 |
|----|------|
| 权威源 | COMPARE 主栏改取 **同一** `perf-suite-all.csv` 默认大 batch |
| 新主栏 | Encaps768 **1.612e6**@3584 · Sign65 **1.708e5**@4096 · Verify65 **5.393e5**@4096 |
| 峰值旁注 | Sign65 **1.715e5**@1792 · Verify65 **5.832e5**@1792（与 PERF 一致；COMPARE 对照仍用默认 B） |
| 窄扫 | 退为脚注 / &lt;1% 交叉印证，不再并列主栏 |
| 相对吞吐 | 窄扫时代两位有效数字曾约：单卡相对 ≈ 0.17 / 0.17 / 0.095；整机估算相对 ≈ 1.39 / 1.37 / 0.76（现主表已改 Product + 6 算子） |

