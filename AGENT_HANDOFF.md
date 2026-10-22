# AGENT_HANDOFF

**日期**：2026-10-22  
**分支**：`main`  
**机时**：**不用了**

## ★ FIPS205（本轮）

已落地 **internal 接口契约收口** + **算子拆分 / 禁止静默截断**（Cursor 模型接手原 Opus 任务）：

- 共享契约：`library/shared/f205_slhdsa_internal/`
- 登记表：`docs/specs/fips205-slhdsa-internal-baseline-registry.md`
- 36 Host：消息超长拒绝、仅标准输出 D2H、Verify reject 路径、`T_io` 文案澄清
- 36 树 `F205_INTERNAL_OP` 目录钉死 KeyGen/Sign/Verify；设备去掉静默截断，改为显式失败 meta
- 性能表 C.0：对外只认「输入已在 NPU → 标准输出 Host 可读」；构图单列；ΣTD 不可作对外端到端

纪要：
- `qa/2026-10/2026-10-22-FIPS205-internal接口契约与Host精确IO.md`
- `qa/2026-10/2026-10-22-FIPS205-算子拆分与禁止静默截断.md`

分支：`cursor/fips205-internal-host-io`

**工程收口（本轮已做，CPU 绿）**：`F205_INTERNAL_OP` 编译面裁剪 + Host `[host_api]/[orch]` 锚点。  
纪要：`qa/2026-10/2026-10-22-FIPS205-KernelLaunch编译面收口.md`

**待主人开服务器**（卡时紧，勿随便开）：精确 D2H + 算子钉死 + 编译面裁剪后 **NPU 全矩阵 T_io 复测**。

主人钉（2026-10-22）：**全测，不裁剪**。
- 矩阵：SHAKE/SHA2 × 6 参数 × KeyGen/Sign/Verify = **36 格**
- 每格三列：`T_io` 单核 · 多核旧编排（`SLH_GRAPH_ORCH=0`）· **当前预构造图重放**（对外主数字）
- 每列 3 轮中位；`[graph_setup]` 单列不进主口径；ΣTD 仅抽测/分解，不对外当端到端
- 正确性：liboqs 对拍；Verify 抽 reject
- 对外口径：输入已在 NPU → 标准输出 Host 可读 的 **`T_io`（图重放列）**

**不做**：CANN 算子目录；官方 ACVP（liboqs 对拍即可）。

## ★ 下一刀

**F203（T-f203-204-reuse-f205）**：主人钉 **Q1=Y · Q2 待分析**；延迟 = **T_io（input→output）** + ΣTD 分解。  
开 Write 等点名。其余见 `qa/TODO.md`。

## 2026-10-22 NPU T_io 全矩阵

- tip `16344e53` · CANNLab 910B3 · **324/324 PASS**
- 表 C.0 已按精确 D2H 三轮中位刷新；详见 `qa/2026-10/2026-10-22-FIPS205-T_io全矩阵重测.md`
