# 2026-10-26 · FIPS203 KEM 满核迁入 stable · 统一 T_io 口径

关键字：**MULTI_INST** · **T_io** · §4 · stable · history 探针退役（测量入口）

---

## 背景

主人钉：每个算法统一性能测试口径（Host `T_io`）。  
先前 §3/§5/§6 已是 T_io；§4 KEM 满核仍走 `ascendc-tests/history/probe-f203-*-multi-inst-kem-*`（gitignored），Host 无 `[T_io]`，故未重测。

## 做了什么

1. **移植脚本** `scripts/fips203_204/port_kem_multi_inst_tio_to_stable.py`  
   - 自 history T23 探针 → **18** 棵 `examples/stable/ml-kem`  
     （512/768/1024 × KeyGen/Encaps/Decaps × aiv/cube）  
   - 设备核入口 `nInst` + Host `ParseMultiInst`；**默认 `MULTI_INST=1`**（Ops12 单例不变）  
   - Host 打 `[T_io] … N=nInst`（窗：输入 H2D 后 → launch → sync → 标准输出 D2H）  
   - `scripts/gen_data.py` / `verify_result.py` 同步 MULTI_INST（默认 1）

2. **满核 lean 脚本**  
   - `kem_param_fullchip_multi_inst_taskdur.sh` / `kem_fullchip_all_params_taskdur.sh`  
   - 改指向 **stable**；主栏 **T_io**；ΣTD 次指标；TSV 含 `tio_us/launches`

3. **静态审计** 18/18：launch 在 T_io 窗内；`N=nInst`；核参含 `nInst`。

## 未做（需卡）

| 项 | 说明 |
|----|------|
| §4 表数字 | 仍 2026-09-29 ΣTD；**开机后**跑全家桶替换 |
| PKE 满核 | §4 范围仍是 KEM KG/Encaps/Decaps；PKE 单例仍 §3 |

## 验收（NPU）

```bash
bash scripts/cannlab/which_npu.sh
# 全家桶（默认 NS_AIV="1 40" NS_CUBE="1 20"）
bash scripts/cannlab/kem_fullchip_all_params_taskdur.sh
# 或单参
PARAM=512 OP=keygen bash scripts/cannlab/kem_param_fullchip_multi_inst_taskdur.sh
```

通过：正确性 PASS；`tio_us` 非 NA；`launches=1`；再刷 `qa/pqc_operators_perf_910B3.md` §4。
