# AGENT_HANDOFF

**日期**：2026-10-22  
**分支**：`main`  
**机时**：**不用了**

## ★ FIPS205（本轮）

已落地 **internal 接口契约收口**（Cursor 模型接手原 Opus 任务）：

- 共享契约：`library/shared/f205_slhdsa_internal/`
- 登记表：`docs/specs/fips205-slhdsa-internal-baseline-registry.md`
- 36 Host：消息超长拒绝、仅标准输出 D2H、Verify reject 路径、`T_io` 文案澄清
- 性能表 C.0：对外只认「输入已在 NPU → 标准输出 Host 可读」；构图单列；ΣTD 不可作对外端到端

纪要：`qa/2026-10/2026-10-22-FIPS205-internal接口契约与Host精确IO.md`

**债**：正式 op_host/op_kernel 拆分；精确 D2H 后的全矩阵 NPU 重测；ACVP/KAT；设备侧截断防御清理。

## ★ 下一刀

**F203（T-f203-204-reuse-f205）**：主人钉 **Q1=Y · Q2 待分析**；延迟 = **T_io（input→output）** + ΣTD 分解。  
开 Write 等点名。其余见 `qa/TODO.md`。
