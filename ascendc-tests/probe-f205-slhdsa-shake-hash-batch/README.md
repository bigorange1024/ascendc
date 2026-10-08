# probe-f205-slhdsa-shake-hash-batch

**E1 Bridge**（`C-SLHDSA-SHAKE-BATCH-BRIDGE`）：把 SLH 形参短消息收成 batch，经共享 `C-SHAKE-XOF`（`ProcessInline` / `RunKernelShakeGeneralUb`）计算，与标量 SHAKE256→n 逐字节对拍。

| 项 | 值 |
|----|-----|
| CT | `T-SLHDSA-SHAKE-VEC` |
| 消息形参 | `pk_seed‖ADRS‖m1` = 64B（ShakeF 规模） |
| 输出 | n=16（SLH-DSA-SHAKE-128） |
| batch | `SLH_BATCH∈{1,8,35}` |
| 平台 | CPU 孪生 + **SIM**（NPU 后置；本探针默认不跑真机） |

## 验证

```bash
cd ascendc-tests/probe-f205-slhdsa-shake-hash-batch
for b in 1 8 35; do
  SLH_BATCH=$b bash run.sh -r cpu -v Ascend910B4
  SLH_BATCH=$b bash run.sh -r sim -v Ascend910B4
done
```

同构参考：[`../pass-shake256-ascendc-toy/`](../pass-shake256-ascendc-toy/)。全链路标量仍见 [`../probe-f205-slhdsa-shake-device/`](../probe-f205-slhdsa-shake-device/)。
