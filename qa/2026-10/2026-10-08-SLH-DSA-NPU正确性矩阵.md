# 2026-10-08 — SLH-DSA + SHAKE toys NPU 正确性矩阵

关键字：**SLH-DSA-SHAKE-128s/f** · **NPU 6/6 PASS** · SHAKE toys 2/2 · HiDevLab · **非交付**

## 范围

| 用例 | 矩阵 |
|------|------|
| `probe-f205-slhdsa-shake128-keygen-device` | 128f/128s × keygen/sign/verify（`ASCENDC_CASE_SUPPORTS_NPU=1`） |
| `pass-shake128-ops-math-toy` / `pass-shake256-ascendc-toy` | `-r npu` |
| `probe-f205-slhdsa-shake128-host` | **SKIP**（盒子无 `liboqs.so`；设备侧 golden 走探针内 `vendor_slh`） |

平台：HiDevLab `hidevlab-npu` · `SOC=Ascend910B3` · `ASCEND_DEVICE_ID=0`。  
stamp：`20261008T085901Z`。

## 结果

### SLH device（vs liboqs golden）

| 参数 | 模式 | 结果 | wall_sec |
|------|------|------|---------:|
| 128f | keygen | **PASS** | 3.253 |
| 128f | sign | **PASS** | 3.055 |
| 128f | verify | **PASS** | 2.853 |
| 128s | keygen | **PASS** | 3.843 |
| 128s | sign | **PASS** | 9.792 |
| 128s | verify | **PASS** | 3.255 |

**device_matrix pass=6/6 fail=0**

### SHAKE toys

| 用例 | 结果 | wall_sec | 备注 |
|------|------|---------:|------|
| shake128 | **PASS** | 2.857 | 首轮因 PATH=py3.12 + PYTHONPATH=py3.10 numpy 失败；装齐 py3.12 numpy 后重跑绿 |
| shake256 | **PASS** | 2.849 | 同上 |

## 证据

- 远端日志：`/tmp/slhdsa_npu_20261008T085901Z.log` · `/tmp/slhdsa_npu_runs_20261008T085901Z/`
- 本地：[`../artifacts/2026-10-08-slhdsa-npu/`](../artifacts/2026-10-08-slhdsa-npu/) · `/opt/cursor/artifacts/slhdsa-npu-20261008T085901Z/`
- 探针 STATUS：[`../../ascendc-tests/probe-f205-slhdsa-shake128-keygen-device/STATUS.md`](../../ascendc-tests/probe-f205-slhdsa-shake128-keygen-device/STATUS.md)

## 结论

SLH-DSA AscendC 实验算子在真机 NPU 上 **KeyGen/Sign/Verify × 128s/f 全绿**（秒级墙钟）；仍为实验探针，**不计入 stable 交付**。与 2026-10-07 同矩阵结果一致（当日亦 6/6）。
