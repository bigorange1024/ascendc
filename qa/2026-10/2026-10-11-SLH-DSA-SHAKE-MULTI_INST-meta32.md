# 2026-10-11 — SLH-DSA-SHAKE MULTI_INST meta@32 + WriteMetaSlot32

关键字：**MULTI_INST** · **128s verify N=40** · **meta 32B** · **WriteMetaSlot32** · **禁标量写 meta[3]** · 对齐 ML-DSA WriteOk

## 现象

HiDevLab NPU：`stable-fips205-slhdsa-verify-aiv-128s` · `MULTI_INST=40` 曾约 **10/40** accept；`MI=2` / `MI=1` / 128f N=40 / CPU MI=2 均绿。

仪器化（TPipe + DataCopy canary + PipeBarrier）后 **40/40** 绿 → Heisenbug：标量 `__gm__` 写 `meta[3]` 在 NPU MULTI_INST 下不可靠；仪器本身（PipeBarrier / TPipe / codegen）掩盖症状。

## 假绿三问

1. **golden 同源？** 否单独问题——golden 仍 liboqs verify accept=1；失败是设备落盘丢写。  
2. **权威交叉？** Host `verify.bin` vs `golden_verify.bin`；仪器后 scalar 与 DataCopy 双路 40/40。  
3. **跨核 Sync？** AIV_ONLY 每核独立实例；根因是**本核标量 GM 写**未进 GM，非跨核缺 Sync。

## 生产修复（候选 A，已落地）

对齐 ML-DSA `WriteOk`：

| 项 | 约定 |
|----|------|
| 设备 meta 槽 | **32B** / 实例（8×uint32；前 4 字业务，后 4 字 0） |
| 写出 | `WriteMetaSlot32`：UB `SetValue` → `PipeBarrier` → `DataCopy` → `PipeBarrier` |
| 禁 | 标量 `gMeta[3]=…`（含 keygen/wots/sign/verify 全部模式） |
| Host | `kMetaBytes=32`；`gen_data` 垫 32B/inst；`verify.bin` 仍紧凑 4×N（取槽 word3） |

未单独 A/B 拆 (b)/(c)/(d)：仪器已证 DataCopy 路径可靠；选与 ML-DSA 同构的耐久方案。

## 同步范围（13 树同内容）

**Canonical**：`examples/stable/.../stable-fips205-slhdsa-verify-aiv-128s/`  
四文件：`aiv_slh_keygen.cpp` · `main.cpp` · `gen_data.py` · `verify_result.py`  
已 `cp` 至 probe + incubating/stable × 128f/128s × kg/sign/verify。  
probe `gen_data.py` 仅 `REPO=ROOT.parents[1]` 不同；改 meta 后须同步改四文件或从 canonical 再拷并恢复 REPO。

## 验收

| 项 | 状态 |
|----|------|
| 去 dbg 仪器 | 已清 |
| Cloud CPU `MULTI_INST=2` 128s verify | **PASS**（meta.bin=64B · accept×2） |
| Cloud CPU `MULTI_INST=2` 128f verify | **PASS**（抽查） |
| HiDevLab NPU `MULTI_INST=40` 128s verify | **PASS** · accept×40 · wall≈2.85s · stamp 复测 2026-10-11T06:09Z |
| HiDevLab NPU `MULTI_INST=40` 128f verify 抽查 | **PASS** · accept×40 |
| HiDevLab NPU fullchip | **PASS** stamp `slhdsa_aiv_fullchip_20261011T061544Z` · pass=12 fail=0 |
| dbg 残留扫描 | **无**（probe+incubating+stable shake：无 `#region agent log` / `DbgWriteOkSlot32` / `/opt/cursor/logs`） |

### HiDevLab 复测命令（同步本树后）

```bash
source /usr/local/Ascend/cann/set_env.sh
export LD_LIBRARY_PATH=/usr/local/Ascend/driver/lib64:/usr/local/Ascend/driver/lib64/driver:/usr/local/Ascend/driver/lib64/common:$LD_LIBRARY_PATH
export ASCEND_DEVICE_ID=0 ASCENDC_CASE_SUPPORTS_NPU=1

# 128s verify N=40（主复测）
cd examples/stable/slh-dsa/shake/slh-dsa-shake-128s/aiv/stable-fips205-slhdsa-verify-aiv-128s
rm -rf input output
MULTI_INST=40 bash run.sh -r npu -v Ascend910B4
# 期望：[OK] verify accept ×40 · [SUCCESS] · 无 [dbg]

# 128f verify N=40（抽查）
cd ../../slh-dsa-shake-128f/aiv/stable-fips205-slhdsa-verify-aiv-128f
rm -rf input output
MULTI_INST=40 bash run.sh -r npu -v Ascend910B4
```
