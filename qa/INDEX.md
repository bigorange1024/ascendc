# qa — 讨论回忆索引

**本 INDEX 的重点**：用**关键字 + 短句**概括**每一天**的讨论，便于定位当月纪要；细节见 `qa/YYYY-MM/YYYY-MM-DD-<关键词>.md`。

遗留总表：[TODO.md](TODO.md)。当月目录：[2026-12/INDEX.md](2026-12/INDEX.md)、[2026-11/INDEX.md](2026-11/INDEX.md)、[2026-09/INDEX.md](2026-09/INDEX.md)、[2026-08/INDEX.md](2026-08/INDEX.md)、[2026-07/INDEX.md](2026-07/INDEX.md)、[2026-06/INDEX.md](2026-06/INDEX.md)、[2026-05/INDEX.md](2026-05/INDEX.md)。

正式交付文档见 `docs/`。

---

## 按时间（新→旧）

### 2026-12-17 — [自举性能目标](2026-12/2026-12-17-自举性能目标.md)

关键字：**希望更优** · **保底接近论文** · 10.24 bit · 0.95 s · 1.13 ms · **需求单=任务书** · NiFHE/crypto 只读

### 2026-12-16 — [950 NTT 端点](2026-12/2026-12-16-950-NTT端点.md)

关键字：**CONNECT_OK** · 阶段1–5 PASS · 四素数端点 · **Q-EXPORT 仍开放** · 自举未开

### 2026-12-15 — [FHE Skills 与知识库梳理](2026-12/2026-12-15-FHE-Skills与知识库梳理.md)
关键字：**FHE 可继承 Skill/KB** · FHE-NTT-01 Host 对照 PASS · q=134348801 · HiDevLab 探活退出码 5 · FHE-NTT-02

### 2026-11-30 — [cann/crypto 开源流程摸底](2026-11/2026-11-30-cann-crypto开源流程摸底.md)
关键字：**gitcode.com/cann/crypto** · CLA · CONTRIBUTING · 950 批处理开源（对象未定）  
**执行 playbook**：[`docs/engineering/cann-crypto开源操作指导.md`](../docs/engineering/cann-crypto开源操作指导.md)

### 2026-11-30 — [PQC→FHE 能力与 Skills 抽象草案](2026-11/2026-11-30-PQC到FHE-能力与Skills抽象草案.md)
关键字：**lattice-npu-core** · 模式卡 · domain-pqc/fhe 分装 · 未改 Skill 文件

### 2026-11-12 — [F203 优化文按 AIV 主线重排](2026-11/2026-11-12-F203优化文按AIV主线重排.md)
关键字：**针对 ML-KEM** · 910 先单核 AIV · PDF 重编

### 2026-11-12 — [F204 优化文首稿](2026-11/2026-11-12-F204优化文首稿.md)
关键字：T-f204-opt-docs · 10 页首稿 · AIV 主线

### 2026-11-12 — [F204 优化文写法钉](2026-11/2026-11-12-F204优化文写法钉.md)
关键字：技术总结模板 · 去翻译腔 · **910 先单核 AIV** · 首稿 PDF 已起

### 2026-11-12 — [ML-DSA 单用例主看 AIV · Cube 对照](2026-11/2026-11-12-MLDSA-单用例主看AIV-Cube对照.md)
关键字：**单 AIV 主路径** · shard 辅助 · **Cube 对照组** · 910B3=950PR

### 2026-11-11 — [950PR Cube SV · device ExpandA 重测](2026-11/2026-11-11-HiDevLab-950PR-Cube-SV-ExpandA重测.md)
**关键字**：`dsa-cube-sv` · N=28 · 12/12 · PERF lean §3/§4

### 2026-11-11 — [910B3 Cube SV · device ExpandA 重测](2026-11/2026-11-11-CANNLab-910B3-Cube-SV-ExpandA重测.md)
**关键字**：910B3 · ExpandA · by-route §4

### 2026-11-06 — [950PR 门禁上板闭环 · dsa-shard9 + lean verify](2026-11/2026-11-06-950PR门禁上板闭环-dsa-shard9与lean-verify.md)
关键字：**GATE_950** · 真分片 9/9 · lean REQUIRE_VERIFY · SLH shard 36/36 · 性能表 [`PERF-950PR-probe-stable-ops-lean.md`](../ascend950-tests/PERF-950PR-probe-stable-ops-lean.md)

### 2026-11-06 — [950PR 跨 launch GM 可见性 · verify/keygen](2026-11/2026-11-06-950PR跨launch-GM可见性-verify与keygen.md)
关键字：**CopyWordsToGm** · verify a-shard · keygen POLY · 44/65/87 NPU PASS

### 2026-11-05 — [登记自有实现上950](2026-11/2026-11-05-登记自有实现上950.md)
关键字：**T-stable-on-950** · `examples/stable` @ Ascend950 · 批处理树已绿≠自研

### 2026-11-05 — [F203 优化文补伪代码](2026-11/2026-11-05-F203优化文补伪代码.md)
关键字：优化伪代码 · Tag5T/融合/prep/满核 · independent\_batch/RegTensor

### 2026-11-05 — [F203 优化文 910/950 分章](2026-11/2026-11-05-F203优化文-910与950分章.md)
关键字：910 vs 950 分章 · 优化设计重心 · TikZ 流程 · 实验分轨

### 2026-11-05 — [F203 优化文加厚](2026-11/2026-11-05-F203优化文加厚.md)
关键字：加厚全表（后被分章稿取代叙事）

### 2026-11-05 — [F203 优化文改论文架构](2026-11/2026-11-05-F203优化文改论文架构.md)
关键字：**T-f203-opt-docs** · 算法/硬件/编程模型/优化/实验 · 参考实现论文铺陈

### 2026-11-04 — [F203 ML-KEM 优化方法 TeX/PDF](2026-11/2026-11-04-F203-ML-KEM-优化方法首稿.md)
关键字：首版 TeX/PDF（11-05 起以论文架构稿为准）

### 2026-11-03 — [950 批处理注释/format + 整仓 TODO 刷新](2026-11/2026-11-03-950批处理注释format与整仓TODO刷新.md)
关键字：**封版 v2.0** · 文档**按算法分篇**优化（**T-f203-opt-docs** / **T-f204-opt-docs** · **T-f205-impl-doc 最低**）· 停方法论讲义

### 2026-11-02 — [ML-DSA incubating a-shard · 表7 归档](2026-11/2026-11-02-MLDSA-incubating-a-shard-表7归档.md)
关键字：**旧 incubating 表7已归档** · by-route 现行 **§7**=stable · incubating **代码树保留**

### 2026-11-02 — [ML-DSA stable 多核单用例目录决策](2026-11/2026-11-02-MLDSA-stable多核单用例目录决策.md)
关键字：**aiv-ntt-shard** · 非 SLH 同目录双模 · **KEM Â 不做 stable** · 9 树 · **CANNLab 910B3 NPU 18/18** · by-route **§7**（唯一分片栏）

### 2026-11-02 — [950PR 批处理 · rebind + 全矩阵 PASS + suite-all](2026-11/2026-11-02-HiDevLab-950PR-批处理真机-glibc阻塞.md)
关键字：Host rebind ≤2.34 · 正确性 **36/36** · **suite-all 144/144** · PERF 18 行主表 · vs 第三方 ≈1.0× · **可关机** · COMPARE vs cuPQC@1×H100（§2.3 核实条件；撤回「整卡吃满」）

### 2026-11-02 — [HiDevLab 950PR · 装机+真机冒烟 · ascend950 隔离](2026-11/2026-11-02-HiDevLab-950PR新机-tailscale装机.md)
关键字：**ascend950-tests** · Ascend91 · 与 910 **不混** · hidevlab IP CONNECT · prepare 绿 · pqc **GLIBC_2.38** FAIL（后半已 rebind，见上条）

### 2026-11-02 — [CANNLab 910B3 重测 · 作废清单写回](2026-11/2026-11-02-CANNLab-910B3重测-F203204作废清单.md)
关键字：**910B3** · DSA shard T_pipe · KEM Â（不宜默认）· Cube KG lean **303/482/725** · by-route 当时 incubating §7/§8（旧 incubating 表7 迁归档；现行 **§7**/§8）

### 2026-11-02 — [HiDevLab 910B2 实测作废 · 910B3 重测准备](2026-11/2026-11-02-HiDevLab-910B2实测作废与910B3重测准备.md)
关键字：**只认 910B3** · 11-01 HiDevLab=**910B2 不作数** · 政策篇

### 2026-11-01 — [按路线性能表](pqc_operators_perf_by_route.md)
关键字：**每路线一张表** · 代码全保留 · **表数只认 910B3** · 源表 [`pqc_operators_perf_910B3.md`](pqc_operators_perf_910B3.md)

### 2026-11-01 — [FIPS203 ML-KEM Â 分片 · NPU T_pipe + lean](2026-11/2026-11-01-FIPS203-MLKEM-Â分片-NPU-T_pipe与lean.md)
关键字：**910B2** · 9/9 · T_pipe≈T_io · ΣTD≪T_pipe · **不宜默认开**

### 2026-11-01 — [FIPS204 ML-DSA 分片 · T_pipe N 扫点](2026-11/2026-11-01-FIPS204-MLDSA-分片-T_pipe-N扫点.md)
关键字：**N=4/8/16** · 推荐仍 **N=16** · KeyGen 对 N 最敏感

### 2026-11-01 — [ML-KEM Cube KeyGen 满核 lean ΣTD · 910B2](2026-11/2026-11-01-MLKEM-Cube-KeyGen-满核lean-ΣTD-910B2.md)
关键字：**§4 †** · N=20 ΣTD **304.5/480.0/726.3** · 不覆盖 910B3 单元格

### 2026-11-01 — [FIPS204 ML-DSA 分片 · NPU T_pipe](2026-11/2026-11-01-FIPS204-MLDSA-分片-NPU-T_pipe.md)
关键字：**910B2** · shard@16 · **9/9** · T_pipe≈T_io−22–39µs · base 不重测

### 2026-11-01 — [待测口径缺口梳理](2026-11/2026-11-01-待测口径缺口梳理.md)
关键字：**T_pipe** · DSA shard×9 P0 · KEM Â 非阻塞 · §4 Cube KeyGen† · 同步 TODO

### 2026-11-01 — [FIPS204 ML-DSA 多核单用例 · NPU lean ΣTD](2026-11/2026-11-01-FIPS204-MLDSA-多核单用例-NPU-lean-ΣTD.md)
关键字：**910B2** · msprof · 18/18 · KeyGen ΣTD **2.85/3.73/4.64×** · shard 主栏应 `T_pipe`

### 2026-11-01 — [FIPS204 ML-DSA 多核单用例 · NPU T_io](2026-11/2026-11-01-FIPS204-MLDSA-多核单用例-NPU-T_io.md)
关键字：**910B2** · 18/18 PASS · KeyGen **1.36/1.96/2.48×** · Sign/Verify 中等正收益

### 2026-11-01 — [FIPS203 ML-KEM 多核单用例 · NPU T_io](2026-11/2026-11-01-FIPS203-MLKEM-多核单用例-NPU-T_io.md)
关键字：**910B2** · KeyGen/Encaps/Decaps · **0.95–1.17×** · 正确性绿 · 实机弱于 SIM

### 2026-11-01 — [FIPS203 ML-KEM Decaps SampleNTT 分片 · SIM](2026-11/2026-11-01-FIPS203-MLKEM-Decaps-SampleNTT分片-SIM.md)
关键字：**KEM_DECAPS_A_SHARD** · 512/768/1024 · **1.08/1.17/1.25×** · 多核单用例弱正收益

### 2026-11-01 — [FIPS203 ML-KEM Encaps SampleNTT 分片 · SIM](2026-11/2026-11-01-FIPS203-MLKEM-Encaps-SampleNTT分片-SIM.md)
关键字：**KEM_ENCAPS_A_SHARD** · SHA3 对齐 · **1.12/1.24/1.34×** · T-f203-204-reuse-f205

### 2026-10-31 — [FIPS203 ML-KEM KeyGen SampleNTT 分片 · SIM](2026-10/2026-10-31-FIPS203-MLKEM-KeyGen-SampleNTT分片-SIM.md)
关键字：**KEM_KEYGEN_A_SHARD** · 512/768/1024 · **1.20/1.40/1.59×** · 多核单用例可行中等

### 2026-10-30 — [Ascend 950 批处理原型 · thirdparty 归档](2026-10/2026-10-30-Ascend950批处理原型-thirdparty归档.md)
关键字：**ascend950-pqc-batch** · 第三方授权 · **未迁交付** · 待 950 复现

### 2026-10-30 — [FIPS204 多核单用例 · NPU 上机就绪](2026-10/2026-10-30-FIPS204-多核单用例-NPU上机就绪.md)
关键字：**dsa-shard** · T_io · 9 树 `[T_io]` · **可安排上机** · 多核单用例可行

### 2026-10-29 — [FIPS204 ML-DSA 三参数×三算子多核分片 · SIM 全矩阵](2026-10/2026-10-29-FIPS204-MLDSA-三参数多核分片-SIM全矩阵.md)
关键字：**KeyGen 2.57/3.46/4.24×** · Sign **1.33/1.28/1.43×** · Verify **1.29/1.39/1.47×** · A_SHARD · **多核单用例可行** · T-f203-204-reuse-f205

### 2026-10-29 — [FIPS204 KeyGen 多核分片 · 44 SIM 详表](2026-10/2026-10-29-FIPS204-KeyGen行分片-F205V2迁移-SIM.md)
关键字：**POLY+PREP N=16** · tick **609224** · 基线 1564851 · **−61%/2.57×** · ROW/POLY/PREP 矩阵 · T-f203-204-reuse-f205

### 2026-10-29 — [SLH T_pipe 口径与重测](2026-10/2026-10-29-SLH-T_pipe口径与重测.md)
关键字：**T_pipe** · 掐头去尾 · 多-launch · **表 9** · 主表 [`pqc_operators_perf_910B3.md`](pqc_operators_perf_910B3.md)（已删无后缀旧名）

### 2026-10-29 — [SLH 1-launch 表回滚 Task Duration](2026-10/2026-10-29-SLH-1launch表回滚TaskDuration.md)
关键字：**表 7.1/7.2/8.1/8.2** · **表 9 单核列** · Task Duration 主栏 · 1-launch · T_io 旁注

### 2026-10-29 — [SLH 性能口径：按实现形态区分](2026-10/2026-10-29-SLH性能口径为何仍用T_io.md)
关键字：**S0/S1/S2/S5** · **表 7.x / 8.x / 表 9** · 1-launch→ΣTD · 现行图→`T_pipe` · 权威表 `_910B3`

### 2026-10-28 — [ML-KEM 算子性能口径回归 ΣTD](2026-10/2026-10-28-ML-KEM算子性能口径回归ΣTD.md)
关键字：**ΣTD 主栏** · T_io 保留 · 1-launch · §3/§4

### 2026-10-28 — [ML-DSA 算子性能口径回归 ΣTD](2026-10/2026-10-28-ML-DSA算子性能口径回归ΣTD.md)
关键字：**ΣTD 主栏** · T_io 保留 · 1-launch · §5/§6 · SLH 仍 T_io

### 2026-10-27 — [Cube KeyGen MULTI_INST CBD 内嵌修复](2026-10/2026-10-27-Cube-KeyGen-MULTI_INST-CBD内嵌修复.md)
关键字：**CORR_FAIL†已清** · CBD 内嵌 · SIM+NPU N=20 6/6 PASS · §4 **36/36** · **卡时不用了**

### 2026-10-27 — [HiDevLab 表 B T_io 救援写回](2026-10/2026-10-27-HiDevLab-表B-T_io救援写回.md)
关键字：**表 B 36/36 T_io** · 救援 rsync · §7/§8 主栏已刷 · **卡时不用了**

### 2026-10-26 — [HiDevLab KEM 满核 T_io](2026-10/2026-10-26-HiDevLab-KEM满核-T_io.md)
关键字：**§4 T_io** · 33/36 PASS · Cube KeyGen N20 CORR_FAIL† · HiDevLab

### 2026-10-26 — [HiDevLab 待 T_io 重测 · 表 A 完成](2026-10/2026-10-26-HiDevLab-待T_io重测-表A完成.md)
关键字：**表 A 72/72 T_io** · HiDevLab · §7/§8 主栏已刷 · KEM cube N20 债

### 2026-10-26 — [待 T_io 重测清单](2026-10/2026-10-26-待T_io重测清单.md)
关键字：**统一主口径 T_io** · ΣTD 旁注 · KEM §4 + SLH 表 A/B · `remasure_pending_tio.sh`

### 2026-10-26 — [FIPS205 性能表收口两模型](2026-10/2026-10-26-FIPS205性能表收口两模型.md)
关键字：**多核单用例** · **N 核每核 K 用例** · `MULTI_INST×BATCH_INST` · 同 T_io

### 2026-10-26 — [FIPS203 KEM 满核 T_io 迁入 stable](2026-10/2026-10-26-FIPS203-KEM满核-T_io迁入stable.md)
关键字：**MULTI_INST** · 18 stable 树 · 满核脚本主栏 T_io · §4 数字待上机

### 2026-10-26 — [FIPS203/204 T_io 完整口径重测](2026-10/2026-10-26-FIPS203-204-T_io重测.md)
关键字：**Ops12 36/36** · **DSA 36/36** · cannlab-npu · §3/§5/§6 换 T_io · tip `2a466984`

### 2026-10-26 — [FIPS203/204 T_io 主口径落地](2026-10/2026-10-26-FIPS203-204-T_io主口径落地.md)
关键字：**Host `[T_io]`** · lean 主栏 · ΣTD 次指标 · 54 Host · 取证见同日

### 2026-10-26 — [FIPS203/204 性能口径取证](2026-10/2026-10-26-FIPS203-204性能口径取证.md)
关键字：**ΣTD vs T_io** · 1-launch · 无中途 Host memcpy · 须联机重测（已完成见上）

### 2026-10-22 — [FIPS205 internal 接口契约与 Host 精确 I/O](2026-10/2026-10-22-FIPS205-internal接口契约与Host精确IO.md)
关键字：**KeyGen/Sign/Verify_internal** · 共享契约 · 精确 D2H · 超长拒绝 · Verify reject · 对外只认 T_io · ΣTD 不作对外端到端

### 2026-10-22 — [FIPS205 算子拆分与禁止静默截断](2026-10/2026-10-22-FIPS205-算子拆分与禁止静默截断.md)
关键字：**F205_INTERNAL_OP** · 目录钉死 · 设备拒截断 · Batch `gMetas[j]` · `VERIFY_TC=reject` 逐槽 · Host BadMsgLen

### 2026-10-22 — [FIPS205 KernelLaunch 编译面收口](2026-10/2026-10-22-FIPS205-KernelLaunch编译面收口.md)
关键字：**编译面裁剪** · `F205_FACE_*` · host_api/orch 锚点 · 待 NPU T_io 复测

### 2026-10-20 — [WOTS SyncAll 相对 Host 两段 · 开销隔离 · NPU](2026-10/2026-10-20-WOTS-SyncAll相对Host两段-开销隔离-NPU.md)
关键字：**软 SyncAll +102 µs** · Host 两段 **+34 µs** · 硬 507015 · 软 MI>1 挂 · **不用 SyncAll** · stamp `…T101346Z`

### 2026-10-20 — [FIPS205 WOTS_PK 批 · 全参数总结](2026-10/2026-10-20-FIPS205-WOTS_PK批-全参数总结.md)
关键字：**128/192/256** · NPU 默认 ON · −15%/−11.5%/−4.2%/−7.1% · SIM 仍 OFF

### 2026-10-20 — [FIPS205 Sign-256f + stable-192 · WOTS_PK 批](2026-10/2026-10-20-FIPS205-Sign-256f与stable192-WOTS_PK批.md)
关键字：**inc/stable 256f −7.1%** · **stable-192f −4.2%** · kN 放开 · NPU 默认 ON · tip `2757b279`

### 2026-10-20 — [FIPS205 Sign-192f · WOTS_PK 批](2026-10/2026-10-20-FIPS205-Sign-192f-WOTS_PK批.md)
关键字：**incubating** · kN=24/kLen=51 · N1K1 **−4.2%** · NPU 默认 ON · tip `f68ad6ab` · stamp `…T092651Z`

### 2026-10-20 — [FIPS205 stable Sign · WOTS_PK 批补测](2026-10/2026-10-20-FIPS205-stable-Sign-WOTS_PK批补测.md)
关键字：**stable** · 首轮开关空转 → 接线后 N1K1 **−11.5%** · NPU 默认 ON · 128f/128s×KG/Sign/Ver 接线 · tip `ccabc5cc`+

### 2026-10-20 — [FIPS205 Sign Host · auth 22 层分片](2026-10/2026-10-20-FIPS205-Sign-Host-auth-22层分片.md)
关键字：**SLH_SIGN_AUTH_SHARD** · 整签 N35 **84407** µs（vs ON 351929：**−76%**）· tip `3b1b08bb` · stamp `…T081648Z`

### 2026-10-20 — [FIPS205 Sign · XMSS auth 7 叶分片](2026-10/2026-10-20-FIPS205-Sign-XMSS-auth-7叶分片.md)
关键字：**SLH_XMSS_AUTH_SHARD** · 7 叶 η@35≈**22.6** · N1=15ms→N35=0.66ms · 整签已串 22 层 · tip `7cfab87d`

### 2026-10-20 — [FIPS205 Sign · XmssNode WOTS_PK 批](2026-10/2026-10-20-FIPS205-Sign-XmssNode-WOTS_PK批.md)
关键字：**SLH_WOTS_PK_BATCH** · Sign N1K1 **407218→346208**（**−15%**）· CPU/NPU 绿 · tip `1f341372`

### 2026-10-20 — [FIPS205 XMSS auth×WOTS 分片稀释](2026-10/2026-10-20-FIPS205-XMSS-auth-WOTS分片稀释.md)
关键字：**154×leaf0** · %Sign **64.6%** · η@35≈**18.9** · 整签上界约 **−60%** · stamp `…T065407Z`

### 2026-10-20 — [FIPS205 HT×shard_pk 含归约稀释](2026-10/2026-10-20-FIPS205-HT-shard-pk含归约稀释.md)
关键字：**SLH_HT_D=22** · 两段×22 · η@35≈**15.4** · %Sign 9.8→0.64 · 整签上界仍 **~9%** · stamp `…T064352Z`

### 2026-10-20 — [WOTS leaf0 shard_pk 两段 launch · NPU](2026-10/2026-10-20-WOTS-leaf0-shard-PK两段launch-NPU.md)
关键字：**SyncAll=507015** · 两段 Host launch · η@35≈**13.7** · vs chain Δ≈+22 µs · stamp `…T062308Z`

### 2026-10-20 — [FIPS205 HT-WOTS 分片稀释上界](2026-10/2026-10-20-FIPS205-HT-WOTS分片稀释上界.md)
关键字：**wots_ht_d_shard** · d=22 · N1=**9.2% Sign** · η@35≈**19.9** · 整签上界约 **−9%** · stamp `…T045940Z`

### 2026-10-20 — [FIPS205 Sign 热路径分片稀释](2026-10/2026-10-20-FIPS205-Sign热路径分片稀释.md)
关键字：**sign_dispatch_shard** · η@35≈18 · 包仅 **0.5% Sign** · 稀释钉死 · stamp `…T043842Z`

### 2026-10-20 — [FORS leaves 分片多 AIV · NPU](2026-10/2026-10-20-FORS-leaves-分片多AIV-NPU.md)
关键字：**fors_leaves_shard** · ProcessInline PRF+F · N=33 η≈7.54 · fors_batch/s≈35.8k · stamp `…T034843Z`

### 2026-10-20 — [WOTS leaf0 分片多 AIV · NPU](2026-10/2026-10-20-WOTS-leaf0-分片多AIV-NPU.md)
关键字：**wots_leaf0_shard** · ProcessInline · N=35 η≈15.5 · leaf0/s≈8.8k · stamp `…T030106Z`

### 2026-10-19 — [P2b Keccak SoA MB · KILL](2026-10/2026-10-19-P2b-Keccak-SoA-MB.md)
关键字：**PermuteFastMb** · L=2/4 corr 绿 · vs_oneshot **0.44/0.36** · **KILL**（同 SHA2 MB）· stamp `…T121400Z`

### 2026-10-19 — [P2a 多 AIV 分片 OneShot · NPU](2026-10/2026-10-19-P2a-多AIV分片OneShot-NPU.md)
关键字：**WriteCorePassSlot32** · 去 subBlock 误杀 · 闸门 1/5/7 全绿 · lean N=7 η≈4.48 · HashF/s≈1.61e6 · stamp `…T115717Z`

### 2026-10-19 — [P2a 多 AIV 分片 OneShot · SIM](2026-10/2026-10-19-P2a-多AIV分片OneShot-SIM.md)
关键字：**bridge_oneshot_shard** · 根因链同 NPU · Cloud CPU 全绿 · SIM 多核曾阻塞（标量写）

### 2026-10-19 — [吞吐向哈希下一步 · 决策](2026-10/2026-10-19-吞吐向哈希下一步-决策.md)
关键字：**KPI=单核独立 HashF/s** · 复用 203/204 · 先多 AIV 后可选 MB · 第一刀 WOTS 同一步 · 红线看实验 · 探针不进 examples

### 2026-10-19 — [SLH-DSA SHAKE-192/256 横切实验](2026-10/2026-10-19-SLH-DSA-SHAKE-192横切实验.md)
关键字：**incubating** · 192f n=24 · 256f/s n=32 · tile=2 · CPU 全绿 · NPU **9/9 PASS** · K8/K1≈0.99–1.12× · **闸门未过不晋级** · stamp `…T074303Z`

### 2026-10-19 — [SLH-DSA stable BATCH_INST NPU 复测](2026-10/2026-10-19-SLH-DSA-stable-BATCH_INST-NPU复测.md)
关键字：**stable** · CANNLab · msprof ΣTD · **108/108 PASS** · stamp `…T030135Z`

### 2026-10-19 — [SLH-DSA stable 合入 BATCH_INST](2026-10/2026-10-19-SLH-DSA-stable合入BATCH_INST.md)
关键字：**stable** · FIPS205 收尾 · 36 树合入 `BATCH_INST` · CPU 11/11 · 脚本 `TREE=stable`

### 2026-10-19 — [FIPS203/204 批处理下一步](2026-10/2026-10-19-FIPS203-204批处理下一步.md)
关键字：**主线转 203/204** · DSA=`RUN_ITERS` vs 独立槽 · KEM 先 Decaps lean

### 2026-10-21 — [liboqs 单线程 ref vs NPU V2](2026-10/2026-10-20-liboqs单线程ref-vs-NPU-V2.md)
关键字：**仅 `gcc -O3 -std=c11`** · CPU 耗时/ΣTD + **cycles** + **op/s** · **FIPS205 实现告一段落** · TODO **T-f205-impl-doc**

### 2026-10-21 — [FIPS203 性能拆解 · 第一性原理](2026-10/2026-10-21-FIPS203性能拆解-第一性原理.md)
关键字：**KPI 分层** · 工作量块 · hash/arith/wait · 并行维 · **不默认抄 F205 V2** · **T-f203-204-reuse-f205**

### 2026-10-20 — [stable SHAKE V2 多核单用例全矩阵](2026-10/2026-10-20-stable-SHAKE-多核单用例-全矩阵-NPU.md)
关键字：**SLH_*_SHARD** · stable 同树 dual-flag · 6×3 NPU ΣTD · 对照 V1 吞吐

### 2026-10-20 — [stable SHA2 V2 多核单用例全矩阵](2026-10/2026-10-20-stable-SHA2-多核单用例-全矩阵-NPU.md)
关键字：**SHA2** · 同协议 V2 · 6×3 NPU ΣTD PASS

### 2026-10-11 — [SLH-DSA 六参数 stable 矩阵](2026-10/2026-10-11-SLH-DSA-六参数stable矩阵.md)
关键字：**六参数** · 满核每核单用例 72/72 · HashF 满核每核 Batch 48/48 · 端到端见主表 §7/§8

### 2026-10-11 — [SLH HashF Bridge 满核矩阵](2026-10/2026-10-11-SLH-DSA-HashF-Bridge满核矩阵.md)
关键字：**HashF Bridge** · 探针 · batch=1/35 · 原主表 §9 迁出 · 与 E2E `BATCH_INST` 分表

### 2026-10-11 — [SLH-DSA-SHA2 stable 满核矩阵](2026-10/2026-10-11-SLH-DSA-SHA2-stable满核矩阵.md)
关键字：**stable** · SHA2-128f/s × KG/Sign/Ver · N=1/40 · stamp `slhdsa_sha2_aiv_fullchip_20261011T070303Z` · **12/12** · 进 `pqc_operators_perf_910B3.md` §8

### 2026-10-11 — [SLH-DSA-SHAKE stable 满核矩阵](2026-10/2026-10-11-SLH-DSA-SHAKE-stable满核矩阵.md)
关键字：**stable** · 128f/s × KG/Sign/Ver · N=1/40 · stamp `slhdsa_aiv_fullchip_20261011T061544Z` · **12/12** · 进 `pqc_operators_perf_910B3.md` §7

### 2026-10-11 — [SLH-DSA-SHAKE MULTI_INST meta@32](2026-10/2026-10-11-SLH-DSA-SHAKE-MULTI_INST-meta32.md)
关键字：**WriteMetaSlot32** · meta 32B · 禁标量 meta[3] · 128s NPU N=40 假绿 → 对齐 ML-DSA WriteOk · 13 树同步

### 2026-10-11 — [SLH-DSA-SHA2 HashF vs liboqs](2026-10/2026-10-11-SLH-DSA-SHA2-HashF-vs-liboqs.md)
关键字：**liboqs h_f** · 六参数 × batch=1/35 · CPU+SIM+NPU · **36/36 PASS**

### 2026-10-11 — [SLH-DSA-SHA2 HashF NPU lean](2026-10/2026-10-11-SLH-DSA-SHA2-HashF-NPU-lean矩阵.md)
关键字：**ΣTD** · 六参数 × batch=1/35 · stamp `sha2_hash_batch_npu_lean_20261011T035835Z` · 12/12 · 禁 wall_sec

### 2026-10-11 — [SLH-DSA-SHA2 六参数单核 OneShot 矩阵](2026-10/2026-10-11-SLH-DSA-SHA2六参数单核OneShot矩阵.md)
关键字：**HashF Bridge** · batch=1/35 · ADRSc/state_seeded · CPU+SIM+NPU · ticks + vs liboqs

### 2026-10-11 — [SLH-DSA-SHA2 六参数用例矩阵](2026-10/2026-10-11-SLH-DSA-SHA2六参数用例矩阵.md)
关键字：**SHA2 六参数** · ADRSc/state_seeded/HMAC/MGF1 · library/sha2_kernel · CPU 全 PASS · SIM wots · 消 bswap+栈溢出

### 常用表 — [PQC 算子性能一览 · Ascend 910B3](pqc_operators_perf_910B3.md)
关键字：**唯一 910B3 性能正文** · KEM/DSA §1–§6 · SLH §7/§8 分项 + **§9 表 9 终表**（`T_pipe`）· **无** `pqc_operators_perf.md` 旧名 · Ascend 950 另开 `pqc_operators_perf_950.md` · HashF Bridge 见 [`2026-10/2026-10-11-SLH-DSA-HashF-Bridge满核矩阵.md`](2026-10/2026-10-11-SLH-DSA-HashF-Bridge满核矩阵.md) · 禁 wall_sec；旧全量台账 [`../docs/history/notes/qa-active-metrics-summary-2026-10.md`](../docs/history/notes/qa-active-metrics-summary-2026-10.md)

### 2026-10-09 — [SLH-DSA 最优哈希路径结论](2026-10/2026-10-09-SLH-DSA-最优哈希路径结论.md)
关键字：**最优=OneShot+PermuteFast** · Bridge 无拷贝 **202421** · PI 批非 SIM 默认

### 2026-10-10 — [SHA2 NPU 单核 lean 矩阵](2026-10/2026-10-10-SHA2-NPU单核lean矩阵.md)
关键字：**实机盖章** · ΣTD · **默认=标量** · B0 优于 MB/PI · 单核 batch · stamp `20261010T170529Z`

### 2026-10-10 — [SHA2 AscendC 优化矩阵](2026-10/2026-10-10-SHA2-AscendC优化矩阵.md)
关键字：**SIM 对照** · SHA-256/512 · probe-f205-sha2-toy · 最终以 NPU 笔记为准

### 2026-10-10 — [SLH-DSA-SHAKE 六参数单核 OneShot 矩阵](2026-10/2026-10-10-SLH-DSA-SHAKE六参数单核OneShot矩阵.md)
关键字：**6 参数** · **batch=35 统一** · 单/批 OneShot · CPU+SIM 全 PASS · ticks 表

### 2026-10-09 — [SLH-DSA 单核单用例与 Batch 最优实现](2026-10/2026-10-09-SLH-DSA-单用例与Batch最优实现.md)
关键字：**单核** · **Batch=N×OneShot** · ProcessInline 批 +21% · 多核后置

### 2026-10-09 — [SLH-DSA OneShot 公平对照](2026-10/2026-10-09-SLH-DSA-OneShot公平对照.md)
关键字：**Bridge/FORS** · OneShot 全面快于 PI 批（+3.9% / +19%）· 同族摊销仍在

### 2026-10-09 — [SLH-DSA WOTS 批变慢根因](2026-10/2026-10-09-SLH-DSA-WOTS批变慢根因.md)
关键字：**OneShot 2995101** · ProcessInline 批 **+11%～23%** · E2 基线修订 · 非正确性回归

### 2026-10-09 — [SLH-DSA E5b/c device 挂批](2026-10/2026-10-09-SLH-DSA-E5bc-device挂批.md)
关键字：**ForsSign PRF 批** · **WOTS PK 批** · CPU Sign=liboqs · WOTS SIM tick 3477036 · SIGN-VEC 仍 open

### 2026-10-09 — [SLH-DSA E5a sign_dispatch](2026-10/2026-10-09-SLH-DSA-E5a-sign_dispatch.md)
关键字：**sign_dispatch** · tick 3770669 · WOTS+FORS 同核 · SIGN-VEC 仍 open

### 2026-10-09 — [SLH-DSA E4 FORS 叶子批](2026-10/2026-10-09-SLH-DSA-E4-FORS叶子批.md)
关键字：**FORS-BATCH** · tick 430590 vs serial 512645（**+16%**）· k=33 · 队首→SIGN-VEC

### 2026-10-08 — [SLH-DSA E2 WOTS 批 + E1 扫线](2026-10/2026-10-08-SLH-DSA-E2-WOTS批与E1扫线.md)
关键字：**WOTS-BATCH** · tick 3322365 vs 3365080（+1.3%）· batch 扫线至 64 · ~1.77× · 队首→FORS

### 2026-10-08 — [SLH-DSA E1 Bridge Probe](2026-10/2026-10-08-SLH-DSA-E1-Bridge-Probe.md)
关键字：**BATCH-BRIDGE** · CPU+SIM PASS · batch 1/8/35 · tick 12220/63591/245253

### 2026-10-08 — [SLH-DSA 批哈希向量化 Expand](2026-10/2026-10-08-SLH-DSA-批哈希向量化Expand.md)
关键字：**T-SLHDSA-SHAKE-VEC** · 独立哈希收批 · SIM 优先 · RG/CT · 队首曾 BATCH-BRIDGE

### 2026-10-08 — [SLH-DSA NPU 正确性 + lean ΣTD](2026-10/2026-10-08-SLH-DSA-NPU正确性矩阵.md)
关键字：**正确性 6/6** · **lean ΣTD 6/6** · msprof op_summary · 禁 wall_sec · 非交付 · [`artifacts/2026-10-08-slhdsa-npu-lean/`](artifacts/2026-10-08-slhdsa-npu-lean/)

### 2026-10-07 — [ML-DSA cube NPU 507057 根因与修复](2026-10/2026-10-07-ML-DSA-cube-NPU-507057根因与修复.md)
关键字：**GetUserWorkspace** · **SetSysWorkspaceForce** · `0x1000000` · cannbot · suspect remote error · 修后 KeyGen/Sign 绿

### 2026-10-07 — [ML-DSA NPU 正确性矩阵](2026-10/2026-10-07-ML-DSA-NPU正确性矩阵.md)
关键字：**正确性 18/18** · **lean ΣTD 18/18** · HiDevLab 910B3 · SLH 不交付 · [`pqc_operators_perf_910B3.md`](pqc_operators_perf_910B3.md) §6 · [`artifacts/2026-10-07-mldsa-npu-lean/`](artifacts/2026-10-07-mldsa-npu-lean/)

### 2026-10-06 — [SLH-DSA-SHAKE-128 冷启动实验（耗时/token）](2026-10/2026-10-06-SLH-DSA-SHAKE-128-冷启动实验日志.md)
关键字：**FIPS 205** · AscendC 实验算子 · KeyGen CPU · WOTS SIM tick **3365080** · 非交付 · token 配额 Agent 不可读

### 2026-10-06 — [ML-DSA cube 性能登记 · TODO 刷新 · 性能表迁档](2026-10/2026-10-06-ML-DSA-cube-incubating-Write性能登记.md)
关键字：**pqc_operators_perf** · TODO 刷新 · T7 cube Stop · `active_metrics_summary`→`docs/history/notes/` · **不用了**

### 2026-10-05 — [cube 升 Γ · incubating Write-prep](2026-10/2026-10-05-cube-升Γ与incubating-Write-prep.md)
关键字：**升 Γ** · CT×3 GRANTED · customspec×9 · **未写码** · **未 push**

### 2026-10-05 — [停机窗口：Sign 补档与 NPU 矩阵](2026-10/2026-10-05-停机窗口-Sign补档与NPU矩阵.md)
关键字：**Sign Reviewer PASS** · NPU 矩阵 dryrun · 升 Γ 话术备好 · **A3b** 性能表刷新 · **不用了**

### 2026-10-05 — [ML-DSA cube Verify 波收口](2026-10/2026-10-05-ML-DSA-cube-Verify波收口.md)
关键字：**VERIFY-CUBE** · 44/65/87 CPU+SIM · tick 对照 · CT Stop · NPU≥10/8

### 2026-10-04 — [cube Sign-44 SIM 栈与挂死](2026-10/2026-10-04-cube-Sign-44-SIM栈与挂死.md)

栈修复（GM/`noinline`/槽池）· CPU ACVP PASS · SIM 编译过、运行挂死（maxReject=1 仍 3600s）

### 2026-10-03 — [ML-DSA cube Sign-44 探针](2026-10/2026-10-03-ML-DSA-cube-Sign-44探针.md)
关键字：**C-DSA44-SIGN-CUBE** · `sig_fused_1` · CPU ACVP PASS · 拒采环固定 Cube 相位 · SIM pending

### 2026-10-01 — [ML-DSA incubating ↔ liboqs RT](2026-10/2026-10-01-ML-DSA-liboqs-roundtrip.md)
关键字：**liboqs_mldsa_ref** · CPU RT **N=1×3 + MI=2 全绿** · SIM 弃用 · **NPU 阻塞** · 门禁 [`fips204-mldsa-incubating-liboqs-promotion-gate`](../docs/specs/fips204-mldsa-incubating-liboqs-promotion-gate.md)

### 2026-09-30 — [ML-DSA-44 Verify Expand](2026-09/2026-09-30-ML-DSA-44-Verify-Expand.md)
关键字：**T-MLDSA-44-VERIFY Stop** · Host tg8×15 · Device E2 Gather+UseHint **/88** · SIM accept **2102017** / reject **2320635** · **main only**

### 2026-09-30 — [ML-DSA-44 Sign Expand](2026-09/2026-09-30-ML-DSA-44-Sign-Expand.md)
关键字：**T-MLDSA-44-SIGN Stop** · γ₁=2¹⁷ + γ₂=/88 · Host×30 · Device SIM **6732003** · **main only**

### 2026-09-30 — [ML-DSA-65 Verify Expand + Host + Device](2026-09/2026-09-30-ML-DSA-65-Verify-Expand与Host.md)
关键字：**T-MLDSA-65-VERIFY** · Host tg10×15 · Device E2 Gather+UseHint · SIM accept tick **3433926** / reject **3123639** · 未升 Γ · 未改 87

### 2026-09-30 — [ML-DSA 多参数组规矩 · 44-KeyGen Expand](2026-09/2026-09-30-ML-DSA多参数组规矩与44-KeyGen-Expand.md)
关键字：**一算子一刀** · formal-method+RG+cannbot · 参数影响分析 · Reviewer · 现行 `T-MLDSA-44-KEYGEN` · 队首 SAMPLE

### 2026-09-30 — [ML-DSA-87 incubating→stable aiv-ntt](2026-09/2026-09-30-ML-DSA87-incubating-aiv-ntt-customspec.md)
关键字：**ML-DSA-87** · stable 晋级 ×3 · **MULTI_INST** NPU mi=1/40 **全绿** · KeyGen pk DataCopy · **B3a** ΣTD/吞吐 · 机不用了

### 2026-09-29 — [DSA WireV2 + KEM 全算子满核 NPU 全量](2026-09/2026-09-29-DSA-WireV2与KEM全算子满核NPU全量.md)
关键字：**DSA** Sign aiv/scalar ΣTD · KeyGen · **KEM满核** ×三参数 ×aiv+cube · **Verify Device V3** aiv tick **5156544**（scalar 5477495 · Δ−5.86%）· CT next=Probe · 未升 Γ · 性能登记 [`active_metrics_summary.md`](active_metrics_summary.md)

### 2026-09-29 — [T23 KEM 多实例 Encaps/Decaps](2026-09/2026-09-29-T23-KEM多实例Encaps与Decaps.md)

关键字：**T23** · aiv+cube Encaps/Decaps 探针 · CPU N=2 · NPU 满核见同日全量纪要

### 2026-09-28 — [Gather-INTT 融合末乘](2026-09/2026-09-28-Gather-INTT融合末乘.md)

关键字：**C-DSA-AIV-INTT** · 融 f 入末层 · 禁 N-pass · CPU+SIM≈16123 · 不声称 Sign S4 完成

### 2026-09-25 — [DSA KeyGen + KEM 满核实机](2026-09/2026-09-25-DSA-KeyGen与KEM满核实机.md)

关键字：**DSA-87** ub/gm PASS · ΣTD 2927/2287 µs · **KEM满核** aiv≤40 cube≤20 · η≈0.99/0.96 · op/s 46.9k/28.3k · 禁 pull · 禁 keepalive · **合 main**

### 2026-09-21 — [SHA3 R4 全量 Ops12 NPU 重测](2026-09/2026-09-21-SHA3-R4-全量Ops12-NPU重测.md)

关键字：**36/36 PASS** · RT **6/6** · **hang=0** · host-arch 门禁 · bundle sync · **禁 git pull** · PKE 曾被 x86 ref 盖坏后补测绿

### 2026-09-21 — [SHA3 R4 NPU 抽检 + lean ΣTD](2026-09/2026-09-21-SHA3-R4-NPU正确性与吞吐.md)

关键字：**798617e0** · hash-heavy 抽检 · 随后被全量重测覆盖

### 2026-09-17 — [incubating Ops12 NPU×10 + stable 晋级](2026-09/2026-09-17-incubating-ops12-npu10-stable晋级.md)

关键字：**12/12 PASS** · **hang=0** · incubating Σ Task Duration · aiv NPU flag · `#交付#` · **12× stable-***（cube/aiv）· **768 cube Encrypt 族 6/6**（prep `k!=3` + decaps h/z）· **512 cube enc fixture** · 不推送

### 2026-09-14 — 准备收尾 · [ML-KEM CLOSEOUT 清单](../graph-tests/ML-KEM-CLOSEOUT.md)

关键字：**Alg.13–18×双路线** · 门禁已齐 · 待 history 归档 · examples 晋级待决策 · Encrypt 机制图已重做

### 2026-09-14 — [Ops12 NPU 编一次×30 + Σ Task Duration](2026-09/2026-09-14-ops12-npu30-task-duration.md)

关键字：**12/12 PASS** · **hang=0** · **Σ Task Duration** · cann-ntt/aiv-ntt · PKE/KEM 分组 · Encaps↔KEM KeyGen 相对排序反转解读 · SKIP_BUILD×30

### 2026-09-13 — [KeyGen/Decrypt/Decaps 双路线 1-launch 过夜](2026-09/2026-09-13-kg-dec-dual-route-1launch-overnight.md)

关键字：**KG16** · **KK07** · **DN16** · **DP07** · **AK-G/AK-K/AD-D/AD-P** · cann-ntt+aiv-ntt · launch=1 · 反卡死 · 仅 cpu/SIM

### 2026-09-13 — [dec_cann_ntt DN16/DP07 1-launch SIM](2026-09/2026-09-13-dec_cann_ntt-DN16-DP07-1launch.md)

关键字：**DN16** · **DP07** · Decrypt/Decaps cann-ntt · launch=1 · 设备 FO · liboqs max=0 · 仅 cpu/SIM

### 2026-09-12 — [单 AIV 全向量 Encrypt/Encaps · SIM](2026-09/2026-09-12-单AIV全向量-Encrypt-Encaps-SIM.md)

关键字：**DEVICE_FULL** · 单 AIV 单 launch · SampleNTT+ByteDecode 设备化 · liboqs max=0 · NPU 防挂死×30 · **少 launch 收口**：AIV=1 / cann-ntt=2（EN15/EP06 cpu+SIM PASS）· **禁傻等**（CANNLab §5.1）

### 2026-09-12 — [单 AIV ML-KEM NTT 抽取与 SIM 对比](2026-09/2026-09-12-单AIV-MLKEM-NTT抽取与SIM对比.md)

关键字：**AV01** · Gather 蝶形 · SIM tick≈7871 · 对照 EN01 Cube

### 2026-09-11 — [Encrypt+Encaps × cann-ntt · SIM-only 战役计划](2026-09/2026-09-11-Encrypt-Encaps-cann-ntt-SIM战役计划.md)

关键字：**SIM-only 强完成** · EN13–EN14 Encrypt×liboqs · EP01–EP05 Encaps（EP03 DEFERRED）· INTT×3303 · 图谱 `rg-enc-encaps-cann-ntt-sim`

### 2026-09-11 — [Decrypt scalar/握手优化 · 实验计划落盘](2026-09/2026-09-11-Decrypt-scalar-握手优化-实验计划.md)

关键字：**计划已锁可上机** · 图谱 `rg-decrypt-scalar-opt` · W1 热点 H2→H3→H1→H4 · 下一刀 **DS-W0 板上复测** · 禁擅自开分支

### 2026-09-11 — [PKE Decrypt 单 launch · profiling 收口](2026-09/2026-09-11-PKE-Decrypt-单launch-profiling收口.md)

关键字：**PKE Decrypt 单 Host launch 融合核** · Chrome Trace JSON · HTML 报告 · TimelineDetail dump 失败钉死 · vector0 scalar≈96.8% · 汇报禁用暗号 ID

### 2026-09-10 — [Launch压缩 · D09/T30 · 新建 NPU 性能一览](2026-09/2026-09-10-launch-reduce-D09.md)

关键字：**RB-D09** · **RB-T30** · Decaps→**2** · 禁改 D08 · SyncAll 环外 · Compress₁ 常数 · **PASS_NPU×30** · QUEUE 1–8；Decaps→2

### 2026-09-10 — [HiDevLab WebIDE 主路径](2026-09/2026-09-10-HiDevLab-WebIDE主路径.md)

关键字：**HiDevLab** · **WebIDE** · **hidevlab_boot.sh** · **SSH 5min 非主通道** · **机上无 GitHub** · **add_custom NPU 冒烟 PASS**

### 2026-09-09 — [Decrypt收口 · KeyGen NPU×30 · KB手册化+图推理重写](2026-09/2026-09-09-Decrypt-Decaps-cannbot重建脚手架.md)

关键字：**正确∧不卡** · **KB 手册化**（机制/检查单）· 图推理重写 · KeyGen NPU×30 · MIX 降为案例附录

### 2026-09-09 — [粘性挂探索收官 · 转向新写 __br-kem-2launch-sticky-1534](2026-09/2026-09-09-粘性挂探索收官与转向新写__br-kem-2launch-sticky-1534.md)

- **要点**：停既有 l18 debug；收官包带分支后缀；**scripts 不合 main**；Agent 转验收测试。来源分支 `cursor/kem-2launch-sticky-1534`。

### 2026-09-09 — [reasoning-graph-skill 入 thirdparty](2026-09/2026-09-09-reasoning-graph-skill入thirdparty.md)

关键字：**Drive zip** · **推理图谱 skill** · **thirdparty/reasoning-graph-skill** · **勿 vendor .cursor/skills** · **`rg-encrypt-cann-ntt` 迁骨架** · **Q-ULT answered** · **正确性/旧l18 仍 open**

### 2026-09-08 — [Encrypt cannbot · Encaps收口 · T27撞名修复 · 待重写Decaps](2026-09/2026-09-08-Encrypt-cannbot重建脚手架.md)

关键字：**Q-ULT** · T23/T24 liboqs · **T27 NPU绿** · auto_gen **prep_custom撞名** · 507000 · **整段重写 Decrypt/Decaps** · **Cloud交替HANDOFF** · 预算180s

### 2026-09-08 — [防断连 · NPU-A/B __br-kem-2launch-sticky-1534](2026-09/2026-09-08-防断连与NPU-AB投递__br-kem-2launch-sticky-1534.md)

- **要点**：长 SSH 禁；`remote_job`/`keepalive`/`run_npu_ab_nohup`；主机自动发现（勿写死）。来源分支 `cursor/kem-2launch-sticky-1534`。

### 2026-09-08 — [Encrypt×cann-ntt 锁定 · 文档底座](2026-09/2026-09-08-Encrypt-cann-ntt文档底座.md)

关键字：**Host编排+迁入cann-ntt** · **EN01–EN09 SIM齐** · **EN10/EN11 NPU不挂** · **EN12 sticky进行中** · **空闲&lt;4min保活** · **禁抄PKE/KEM**

### 2026-09-07 — [NPU_SUITE · ENCRYPT-GAP · 上机N11–N14 · EARLY](2026-09/2026-09-07-NPU套件单轮全绿与RxN.md)

关键字：**N11 C2×7绿** · **N12 E17/E18非充分** · **N13 TRACE空槽r11** · **N14污染r1** · **下一刀EARLY** · **请关机**

### 2026-09-07 — [Encrypt · cannbot + ER01/ER02](2026-09/2026-09-07-Encrypt-cannbot与ER01交接.md)

关键字：**主控/subagent** · **ER03 PASS/X27** · **ER05 PASS/X29 · SIM暂停等NPU** · **禁 commit/push**
### 2026-09-06 — [Encrypt 无卡死：知识库+新图谱](2026-09/2026-09-06-Encrypt无卡死知识库与新图谱.md)

关键字：**专属知识库** · **rg-encrypt-npu-hangfree** · E01–E07 toys · SHAKE+NTT+basemul+INTT · SET4 · ≠Tag5T

### 2026-09-06 — [Encrypt 卡死重写 · T01 PASS · 开 T02](2026-09/2026-09-06-Encrypt卡死重写T01与T02.md)

关键字：**限时实验** · **禁复踩失败路线** · **每刀前遍历 KB+图** · **T01 1/3 握手 PASS** · **T02 生产 GATE 时序**

### 2026-09-04 — [PKE Enc/Dec 实机短报 · 老挂点](2026-09/2026-09-04-PKE-EncryptDecrypt实机短报老挂点.md)

关键字：**PKE Encrypt 第7轮 l18** · **Decrypt FORCE 第1轮 prod input** · 老挂点未消 · 极短回报

### 2026-09-03 — [Encaps/Decaps 真 2-launch · GATE · prep∈MIX](2026-09/2026-09-03-Encaps-Decaps真2launch与GATE.md)

关键字：**prep_ntt|l18** · **GATE 4/8** · TRACE **`0/16` 空** · Host 折 μ SIM 绿 · **Decrypt hang 单独开图** · 勿升 notes

### 2026-09-03 — [Encrypt 卡死 · 推理图谱 · toy 近目标](2026-09/2026-09-03-Encrypt卡死图谱与toy近目标.md)

关键字：**`docs/history/reasoning-graphs/rg-encrypt-l18.yaml`** · **Decrypt 独立 `rg-decrypt-fused.yaml`** · **DGT-1 SoftSync toy** · **Q-ULT NPU 不卡+正确** · **GT-1..7 SIM 绿** · **DataCopy TRACE** · **`graph-tests/`** · 禁全量 SIM 磨 FSM · 禁空耗催上机


### 2026-09-02 — [实机 l18 粘性 · TRACE 107002 · 安全拆分（当日 3-launch）](2026-09/2026-09-02-实机l18粘性与TRACE-107002.md)

关键字：**粘性≠out** · **`107002` CONTEXT_NULL** · TRACE 子线程未 SetDevice · 当日默认 prep|ntt|l18 · fused 嫌疑双 Cube · 终态见 09-03

### 2026-09-01 — [有界演示 · 合稿删 · 方法论两阶段收口](2026-09/2026-09-01-有界演示路径拓扑与合稿衔接片删除.md)

关键字：有界演示 **入目标边数锁定** · 缺项路径一次画全 · 合稿衔接片 **已删** · 对外 **两阶段（补缺/推进）** · **约束→形式语言** · **状态→自动机** · 清单→依赖差分（阶段 1 内）· 领导向三句验收

### 2026-08-31 — [方法论演示 · 开局批量底座 · 并排对比](2026-08/2026-08-31-方法论演示开局批量底座.md)

关键字：`seedProven` · **两路开局底座对齐** · **封装/解封 compare 并排** · 同节拍 · 解封约 105万/143万拍 · 对外可读文案

### 2026-08-19 — [教材第9章对照实验 · KEM 清单 · 实机测准](2026-08/2026-08-19-教材KEM清单与实机测准.md)

关键字：**第9章 A/B/C Decaps** · **表 A 14 档** · **§8 逐步指令** · **§9 Cloud Decaps 清理** · **`MSPROF_MODE=app`** · **`npu_kem_one_trip.sh`** · **kernel_details 求和** · 先 SIM 后实机

### 2026-08-18 — [领导汇报回填 · 同事向方法论标题](2026-08/2026-08-18-领导汇报回填与同事向标题.md)

关键字：CASE-002 **效果不错** · 效率/token 满意 · **底层首用例几个月超出当前方法** · 跨域样例 **ML-DSA** · 同事向讲义分轨

### 2026-08-18 — [实机 NPU 脚本套件 · 卡死恢复 · Decaps msprof 分段](2026-08/2026-08-18-实机NPU脚本套件与卡死恢复.md)

关键字：**`npu_kem_real_machine_suite.sh`** · **`npu_device_map` 分卡 stable=1 / examples=2 / tests=3** · **`npu_card_guard`/`npu_run_case`** · Decaps **D/E msprof 分段** · 无 liboqs · **alg15→stable run 对齐** · 默认 **SKIP_L18_RISK**

### 2026-08-12 — [main 拉取 · decrypt SHARED_INC 修复 · stable×7 全绿](2026-08/2026-08-12-main拉取与冒烟.md)

关键字：`SHARED_INC`/`acl_session` · stable decrypt SIM 编译修复 · **1024 stable×7 CPU+SIM PASS** · 已推 main

### 2026-08-05 — [l18_l19 卡死初步诊断 · 实机最小实验（≤4 刀）](2026-08/2026-08-05-l18卡死初步诊断与实机最小实验.md)

关键字：Encaps/Decaps 卡在 **`f203_encrypt_l18_l19` SynchronizeStream** · 收束 **MIX CrossCore**（非 pack/FO）· 假设序 **污染→GATE 4/8→INTT 1/3→NTT** · **`F203_L18_TRACE` 槽位读法** · 禁止未读 trace 改 FSM · **附录**：他仓 Cloud 纯装 CANN 通过；**禁持久 shell source set_env.sh**（已写入 Cursor-Cloud 说明）

### 2026-08-03 — [实机 device1 上 l18_l19 复跑死锁 · 缺省 ASCEND_DEVICE_ID 改回 0](2026-08/2026-08-03-实机device1-l18复跑死锁.md)

关键字：stable/探针卡在 **`l18_l19` SynchronizeStream** · **订正**：device0 能跑≠device1 坏，是**同卡脏退污染** · 前置 alg19 错 + alg20/21 卡死 · **`DeviceGuard` + LUT 硬失败 + `F203_L18_TRACE`**（Cloud 按纪要 §4 接手）

### 2026-07-31 — [借入 NPU 机体检回填 · 910B4 / CANN 9.1.0-beta.3](2026-07/2026-07-31-借入NPU机体检回填.md)

关键字：**aarch64** · cann→**9.1.0-beta.3** · toolkit/latest≡cann · **CANN_HOME 回写** · add_custom/toy-mix/**1024 探针×7**/**stable×7** 上板 env · `ASCEND_DEVICE_ID` 缺省曾为 1（**08-03 改回 0**）· **`scripts/msprof_run.sh`**（默认不采集）· **零 thirdparty 可跑**：Encrypt LUT 三级候选 + **`library/shared/f203_kem_ref`** · 软链 `ln -sfnr` 相对化 · WSL 14 用例 CPU×2 轮 + SIM 全绿

### 2026-07-30 — [实机 NPU 环境排查方案 · `add_custom` 上板适配清单](2026-07/2026-07-30-实机NPU环境排查与add_custom适配清单.md)

关键字：**借用实机只读体检（不装/不改/不 sudo）** · `find set_env.sh` + 反推 `CANN_HOME` · **`scripts/env.sh` 写死 `~/Ascend/cann` = 唯一上机即挂点** · `main.cpp` `deviceId=0` · `verify-cann.sh` 非 WSL 须降 WARN · **本轮仅落文档不改码** · T2-npu-env

### 2026-07-29 — [汇报采用 CASE-002 v4 · Cloud 稿差距复盘](2026-07/2026-07-29-汇报采用CASE002-v4与对照页版式.md)

关键字：**采用 v4** · Cloud 合稿=工程复盘 vs v4=领导短讲 · 对照页条形图缺口 · **已回填：领导会效果不错**

### 2026-07-28 — [T18 PKE ref 链接修复 · Cloud KEM RT](2026-07/2026-07-28-T18-PKE-ref链接修复.md)

关键字：**T18 关闭** · `indcpa_enc/dec` hidden 非改名 · `ml_kem_1024_ref` `.o`+fips202+`internal.a` · Cloud 三组 KEM RT 全绿

### 2026-07-27 — [768 收尾复盘 · 512 W0–W4+glue · 文档刷新](2026-07/2026-07-27-768收尾复盘与文档刷新.md)

关键字：**768/512 有条件完成** · **glue-c** · **额度复盘** · **Rule/Skill 分层落地** · **换 Agent/HANDOFF** · **用语清扫** · `$规格$`+`【预研】`

### 2026-07-26 — [教材第7章 · 1024 迁移 · 768 W0–W4](2026-07/2026-07-26-教材第7章流程图与对照图.md)

关键字：第7章 TikZ · **ml-kem-1024 迁移** · **768 P0→W4 + glue** · 幽灵 none · WSL RT/P0 main+CT 均绿（偶发仍记宿主机）

### 2026-07-25 — [Decaps 交付树回灌 CT 工程小改](2026-07/2026-07-25-Decaps交付树回灌CT工程小改.md)

关键字：`Decaps` · 无 `-ct` 回灌 · liboqs RT · **第7章成文** · **去翻译腔**

### 2026-07-24 — [第7章 CT → Decaps device PASS · 非 NPU 压测收尾](2026-07/2026-07-24-第7章CT与Decaps-device-PASS.md)

关键字：`CT_decaps` · **T19b/c** · **`-ct` 改名**避 main · **拒绝 SIM** · KAT **CPU×10+SIM×3** · **roundtrip CPU+SIM** · `M_FILE` 修复 · 未跑 NPU · 引用审计 · 中文注释 · 五指标对照 · **T22** CT 三树 tick 入 [`active_metrics_summary.md`](active_metrics_summary.md)

### 2026-07-23 — [形式方法教材导论实质 · 第3章冻结](2026-07/2026-07-23-形式方法教材导论实质与第3章冻结.md)

关键字：`correctness 引子` · **开放生成≠合法派生** · **证书闭包受控搜索** · 第3章**先保持**、汇报再删 · `research/formal-lang-dag`

### 2026-07-21 — [连续 SIM tcache 对照矩阵](2026-07/2026-07-21-连续SIM-tcache对照矩阵.md)

关键字：公司 C0–C5×3 **18/18 绿** · 家里 EXP1–4b 全绿 · **两侧均未复现 tcache** · 归类 CAModel/glibc 偶发 · **不改** roundtrip/stable

### 2026-07-20 — [Decaps `#交付#` stable · registry · 六算子齐](2026-07/2026-07-20-Decaps交付stable与registry.md)

关键字：**【预研】**→**`#交付#` stable Decaps（无 `-ct`）** · **T19i SIM 3 全链齐** · **冻结 KEM correctness×3** · **`stable_kem_liboqs_roundtrip`** · **WSL 连续 SIM `tcache` 偶发** · **T13b/T11 关闭** · **挂账 T23** · **幽灵清理**

### 2026-07-18 — [Decaps pass-fix · incubating customspec](2026-07/2026-07-18-Decaps-pass-fix与incubating-customspec.md)

关键字：`probe` → **`pass-fix-…-decaps-device-k4`** · **`$规格$`** [`exp-…-kem-decaps-k4`](../examples/incubating/ml-kem/ml-kem-1024/exp-fips203-mlkem-kem-decaps-k4/) customspec · 下一【预研】

### 2026-07-17 — [Decaps device 全链 PASS · T2 单库](2026-07/2026-07-17-Decaps-device-全链-PASS.md)

关键字：`INTEGRATION_PLAN` 先E后D · **T19b/c 全链 + E3 PASS** · **T2 单库+1-session PASS**（D**286k**+E**745k**）· `prepare_dec_shim` · scripts Decaps→device

### 2026-07-15 — [TODO · T19a · Encaps `#验收#` → stable · 能力DAG](2026-07/2026-07-15-TODO与T19a-Encaps-device-PASS.md)

关键字：`TODO` · **T20 关闭** · [`active_metrics_summary.md`](active_metrics_summary.md) · **T19a PASS**（tick **721010**）· **Encaps → `pass-fix-…`** · scripts Encaps 默认 · **`$写规格$` +【预研】exp Encaps CPU/SIM PASS**（tick≈**721k**）· **`docs/research/` 恢复** · **已验证能力 DAG 预研方法论 TeX/PDF** · 下一 **T19b/c** 或 Encaps `#交付#`

### 2026-07-14 — [KEM/PKE 默认哈希 RNG · `#交付#` · add_custom `-r/-v`](2026-07/2026-07-14-KEM-KeyGen-incubating预研重写.md)

关键字：`fips203_host_rng` · **PKE/KEM 默认 SHA3/SHAKE**（`SEED_D=` 仍可定点）· KEM KeyGen `#交付#` · add_custom **`-r/-v`** · `runtime_env` · Cloud 二次绿

### 2026-07-13 — [thirdparty · KEM KeyGen 规格重置 · T21](2026-07/2026-07-13-thirdparty外部仓清单.md)

**六仓 URL** · **debug：dk@1152 / SyncAll** · **删 stable+exp 实现，仅留 customspec** · **T21** · **AGENT_HANDOFF**

### 2026-07-10 — [Decrypt `#交付#` → stable · 统一整数 Compress/Decompress · KEM KeyGen pass-fix](2026-07/2026-07-10-Decrypt交付stable.md)

**Decrypt `#交付#`** · PKE roundtrip×10+1 · **统一整数向量 Compress/Decompress 验收** · **Compress §8 业界对比定稿** · **Alg.19 KeyGen → pass-fix** · **下一：T19a Encaps device**

### 2026-07-09 — [Encrypt 默认 SIM_DIRECT + 工程债 1–3 + 路线 11 关闭 + Encrypt `#交付#`](2026-07/2026-07-09-Encrypt默认SIM_DIRECT.md)

**默认 `SIM_DIRECT=1`** · **Encrypt `#交付#` → stable** · **Decrypt exp 注释+Alg.15 I/O 收紧**（tick **283290**）· 家里续 KAT/roundtrip/`#交付#`

### 2026-07-08 — [Compress/ByteEncode 扩档、tail pack PASS 晋级、内核超时口径](2026-07/2026-07-08-Alg14-tail-pack探针.md)

**compress/decompress/byteencode/bytedecode *-d-vec-k4** · 四算子宏分层定稿 · **compute-tail SIM 1 launch 154781**（Phase C 内联 pack）· 笔记 ByteEncode 选型 · tail pack · tiling · sepolyvec8 CAModel FPE

### 2026-07-07 — [全仓 ASCENDC_SIM_HOST_MODE 强制 + decaps 接线](2026-07/2026-07-07-CPU-SIM-launch分叉约定.md)

**分叉指南 §4.1** · decaps `decaps_2session` · 废弃 `KEM_DECAPS_SIM_2SESSION` · `library/shared/INDEX` 选项表

### 2026-07-07 — [Encrypt prep/compute 晋级 pass- 与 CPU/SIM 分叉](2026-07/2026-07-07-CPU-SIM-launch分叉约定.md)

**全仓宏 `ASCENDC_BUILD_*` + `ASCENDC_SIM_HOST_MODE`** · 废弃 per-probe `F203_FEAS_*` · decaps 迁 `decaps_2session`

### 2026-07-06 — [Alg.14 Encrypt compute 行 18–19 单 launch 与 UB 驻留](2026-07/2026-07-06-Encrypt-compute单launch与UB驻留.md)

**3 launch CPU+SIM PASS** · **`F203_FEAS_FUSED=1` 单 launch SIM PASS**（~130s）· **û 驻留 UB** · `ProcessFromLocal` · **SIM 标量写 GM / MTE 读不可见** · FSM **GATE 4/8** · 单 launch **CPU 不支持** · 待 **kP=5 / v / decode / prep 拼接**

### 2026-07-03 — [Alg.21 Decaps SIM 单 session 根因定位 + 设备 FO + liboqs KEM 测试脚本](2026-07/2026-07-03-Alg21-Decaps-SIM单session根因.md)

**PhaseE-only PASS** · **完整单 session 首错 at_r5** · **Phase-D 触发 CAModel session 状态残留** · SIM 默认 2-session · **设备 FO/拒绝路径** · **KEM run.sh 默认全量** · **`liboqs_kem_vs_ascendc` 四阶段 + `roundtrip_kem` 闭环 CPU 全绿** · **kem.keygen 旁路 A（`KEM_KG_EXT_SEED`）相同随机字节批测 11/11** · **Encaps/Decaps 分项 kat（固定 stash；liboqs 造 c 测 decaps）CPU+SIM PASS** · **KEM 三探针 build profile 隔离** · **keygen flaky 不加重试，单独定位**

### 2026-07-02 — [KEM Alg.19 交付、Alg.20 Encaps 写码、Alg.21 Decaps 首版与 SIM 污染](2026-07/2026-07-02-KEM-Alg19-KeyGen交付与命名纠正.md)

**T6 PASS** · **T7a CPU+SIM PASS** · **T7c 有条件 PASS** · **Alg.21 SIM 两段 session** · **单 session c' 污染待修**

### 2026-07-01 — [liboqs 三阶段验证、Compress_5 修复与 KEM Alg.19 KeyGen](2026-07/2026-07-01-liboqs验证与KEM-Alg19-KeyGen规划.md)

**liboqs_pke_vs_ascendc** · **`Compress_5` `(1<<26)`** · **frozen-fix-f203-alg19-kem-keygen-correctness-k4 规划** · 设备全链 KEM · T14b 关闭 · **T6 进行中**

### 2026-06-30 — [funckey ≥ 5 → 507000 + Encrypt G5 + Decrypt G4 + PKE round-trip](2026-06/2026-06-30-funckey-507000本地独立验证.md)

`F203_FUNCKEY_EXPERIMENT` · G5/G4 CPU+SIM max=0 · **`scripts/roundtrip_pke_*` device 闭环** · Gate/2launch 冻结

### 2026-06-29 — [KeyGen 双 AIV / Encrypt G5](2026-06/2026-06-29-KeyGen双AIV并行fork探针.md)

**fix-dual-aiv** · liboqs KAT ✅ · **Alg.14 Encrypt G5 CPU 全链 ✅** · **SIM c.bin 阻塞** · G3 审计 §9.9–§10

### 2026-06-28 — [KeyGen pass 前缀 / 子轨重命名 / Phase A 冻结 / exp 交付](2026-06/2026-06-28-KeyGen探针pass前缀与生产IO.md)

**pass-fix keygen** · **alg7/lines3-7/lines8-15 子轨重命名** · **Phase A frozen** · **exp 自包含** · **KAT** · **backup-project.sh**

### 2026-06-26 — [标量探针冻结 / KeyGen SIM prep a_hat workaround](2026-06/2026-06-26-标量探针冻结.md)

KeyGen **stable** · prep **双 AIV 并行 Â** ✅ · KAT ✅ · [AGENT_HANDOFF.md](../AGENT_HANDOFF.md) 每日交接

### 2026-06-25 — [KeyGen prep 单 TPipe / 性能优化路线图 2134](2026-06/2026-06-25-KeyGen-prep优化路线图.md)

Step4 **2 launch** · prep **454170** · Opt-2/4 ✅ · **exp-keygen-k4** 夜间批跑

### 2026-06-24 — [Alg.7 单 poly 验收 / R5 compact / 16-poly Â](2026-06/2026-06-24-Alg7单poly验收与R5向量compact.md)

单 poly **â PASS** · R5 向量 compact **暂停** · **16-poly Â** · **KeyGen G0–G4 CPU+SIM PASS**

### 2026-06-23 — [Alg.7 SampleNTT / Phase A 向量化实验](2026-06/2026-06-23-SampleNTT-PhaseA向量化讨论.md)

设备 `a_hat` Phase 1 PASS · A-v1~v4b SIM tick · **d12 POC PASS** · **rej 批量+Min+mod §13** · **d1/d2 交错 ROM Gather §14** · **shake_xof LocalTensor I/O §15** · **XOF 672B §16** · **672 vs 504 tick §17** · **rej 剔除双方案 §18** · 默认 **`F203_ALG7_REJ_IMPL=1`** · **Alg.14 Encrypt G3 fake-Â 审计+统一 g3_linear §Alg.14**

### 2026-06-19 — [ByteEncode prefetch 合入 v2 + SIM 性能复测](2026-06/2026-06-19-ByteEncode12-only探针与prefetch实验.md)

prefetch 合入 vec-k4-v2 · **77958 全链路 tick** · NTT/内积/ByteEncode 单用例 SIM 表

### 2026-06-18 — [内积 a_hat 布局 & 2s1e NTT+行18 UB 融合 & exp-k4 FIPS 预研](2026-06/2026-06-18-内积布局与NTT内积UB融合讨论.md)

NTT+内积 UB 融合 · **全链路 86120 tick**（tile32 encode，6/19 被 prefetch **77958** 取代） · exp-k4 FIPS CBD CPU/SIM ✓

### 2026-06-15 — [ByteEncode₁₂ 向量、Scatter 与剩余热点](2026-06/2026-06-15-ByteEncode12向量与Scatter讨论.md)

ByteEncode₁₂ 向量探针 · 910B4 无 Scatter · pack+DataCopy · basemul 仍标量 · CPU/SIM ✓

### 2026-06-12 — [F203 Alg.13 行 18、TQue、MLKEM NTT poly-batch 定稿](2026-06/2026-06-12-F203-alg13行18-TQue与模运算讨论.md)

alg13 16–18 验收 · TQue/mod · **poly-batch 权威探针定稿** · 每 AIV 完整 poly · alg13 待迁移 T11

### 2026-06-11 — [engineering-notes、DataCopy、exp-int8 tiling](2026-06/2026-06-11-ascendc-engineering-notes与数据搬运.md)

engineering-notes · DataCopy 知识库定稿 · exp-int8 多核 tiling · NTT `Matmul<>` 废弃冻结 · CPU/SIM 同步

### 2026-06-10 — [F203 MIX：merged_kyber 与 limb6](2026-06/2026-06-10-F203-MIX-merged_kyber路线与limb6.md)

merged_kyber 探针 · poly2/8 batch NTT · exp-sepolyvec8-ntt-k4 CPU+SIM

### 2026-06-09 — [AscendC 平台与 CANN 文档索引](2026-06/2026-06-09-AscendC平台与CANN文档索引.md)

AscendC 9.0.0 · KernelLaunch §六 · NTT 实现备忘 §七（int8 Cube、位运算、mod 多方案未定）

### 2026-06-08 — [Rule/Skill 落地与 FIPS 203/204 终极目标](2026-06/2026-06-08-Rule-Skill落地与FIPS203-204终极目标.md)

Rule/Skill · ML-KEM1024 KeyGen规划 · liboqs · 明日开工 · FIPS203+204

### 2026-05-19 — [目录规划与资料库结构](2026-05/2026-05-19-目录规划与资料库结构.md)

library/docs/qa 分工 · 仅根 README · 各目录 INDEX 侧重点

---

## 命名与归档（强制）

| 规则 | 说明 |
|------|------|
| **路径** | `qa/YYYY-MM/YYYY-MM-DD-<中文关键词>.md` |
| **每日一篇（默认同分支）** | 同一自然日、**同一分支**默认一份纪要；新讨论追加到当日文件 |
| **同日多份（跨分支）** | 不同分支各自实验、内容难以合并时，**允许同日多份**；用分支/战役关键词区分文件名，文首标明分支 |
| **文件名** | `YYYY-MM-DD-<关键词>.md`（可含分支/战役缩写） |
| **标题** | 文件名与文首标题含当日讨论**关键词**（可随当日追加话题更新文件名/标题，须同步 INDEX） |
| **根目录** | `qa/` 根下仅 **`INDEX.md`**、**`TODO.md`**、平台性能表 **[`pqc_operators_perf_910B3.md`](pqc_operators_perf_910B3.md)**（950 另册）与 **`YYYY-MM/`** 月目录，**不**直接放日纪要；粗产物可放 [`artifacts/`](artifacts/)（见该目录说明）。旧 `active_metrics_summary.md` 已归档至 `docs/history/notes/`；**已删除**无后缀 `pqc_operators_perf.md`。 |

---

## 维护

- 当日有新讨论 → 编辑 `qa/YYYY-MM/YYYY-MM-DD-….md`，更新本 INDEX **一行**关键字、当月 `INDEX.md`、`TODO.md`（若有遗留变更）。
- 新日 → 在对应月目录**新建一篇**，勿复制昨日文件当模板除非有意延续结构。
- 2026-09-12：单 AIV ML-KEM NTT 抽取 AV01；SIM tick≈7871；对照 EN01；作基础积木、Encrypt 重写另议

| 2026-09-18 | [stable Ops12 512/768 NPU 正确性+RT](2026-09/2026-09-18-stable-ops12-512-768-NPU.md)（**24/24** · RT **4/4**） |
| 2026-09-18 | [stable Ops12 512/768 `#交付#` + SIM](2026-09/2026-09-18-stable-ops12-512-768-交付SIM.md) |
