# AGENT_HANDOFF

**日期**：2026-10-04  
**分支**：`main`（用户授权本波 push；**禁分叉**）  
**机时**：NPU 暂不可用（cube-Sign 探针仍禁 `-r npu`）

## ★ 当前真相

- CT：`T-MLDSA-CUBE-SIGN-WAVE` · cube-Sign **44/65/87 CPU+SIM ACVP 全绿**
- 探针：
  - `probe-f204-cube-sign-device-44` · tick **7468511** · σ=2420
  - `probe-f204-cube-sign-device-65` · tick **4187034** · σ=3309 · sk=s1/s2/t0 三墙
  - `probe-f204-cube-sign-device-87` · tick **5013436** · σ=4627
- KeyGen cube 波（44/65/87）前序已齐，本提交一并入库
- 硬教训：Cube 叶子须 KeyGen-like **plain inline**（`ASCENDC_NOINLINE` → SIM SyncAll 挂死）；sk 批>16 禁拼 16+1，用分墙

## 下一刀

- 用户授权后：拒采 `ctrl` 门控跳过后续空转 Cube 墙等工程优化实验（仍 main、不分叉）
- Verify cube 波未开；禁 examples/ 直至 GRANTED

### 证据
- `/opt/cursor/artifacts/sign{44,65,87}_{cpu,sim}_*_pass.log`
- 各探针 `STATUS.md` / `_artifacts/STATUS_TURN.txt`
