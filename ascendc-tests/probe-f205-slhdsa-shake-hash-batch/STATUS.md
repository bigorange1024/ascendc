# STATUS — probe-f205-slhdsa-shake-hash-batch

| 项 | 值 |
|----|-----|
| **目的** | E1 Bridge + E2/E3 WOTS leaf0 批 SHAKE |
| **能力** | `C-SLHDSA-SHAKE-BATCH-BRIDGE` · `C-SLHDSA-WOTS-BATCH-SIM` |
| **设备代码** | `library/shared/shake_xof_kernel` + 本目录 UB |
| **NPU** | 后置（`ASCENDC_CASE_SUPPORTS_NPU=0`） |

## E1 Bridge（`SLH_PROBE=bridge`）

| 环境 | batch∈{1,8,35} | 扩展扫线 {2,4,16,32,48,64} |
|------|----------------|---------------------------|
| CPU | **PASS** | — |
| SIM | **PASS** | **PASS** |

SIM Total tick（Ascend910B4）：

| batch | tick | per_msg | vs b×12220 |
|------:|-----:|--------:|-----------:|
| 1 | 12220 | 12220 | 1.00× |
| 2 | 20500 | 10250 | 1.19× |
| 4 | 33850 | 8463 | 1.44× |
| 8 | 63591 | 7949 | 1.54× |
| 16 | 119853 | 7491 | 1.63× |
| 32 | 223686 | 6990 | 1.75× |
| 35 | 245253 | 7007 | 1.74× |
| 48 | 333615 | 6950 | 1.76× |
| 64 | 442550 | 6915 | 1.77× |

→ batch↑ 有摊销；32–64 附近趋于 ~6900 tick/msg（约省 43% vs 多次 batch=1）。

## E2/E3 WOTS leaf0（`SLH_PROBE=wots_leaf0` · 128f）

| 环境 | 结果 | 备注 |
|------|------|------|
| CPU | **PASS** | vs Python/liboqs pk=`82ac0d8e…0045` |
| SIM | **PASS**（干净独占重跑） | Total tick **3322365** · `/opt/cursor/artifacts/e2-wots-sim-clean.log` |

| 对照 | tick | 相对 |
|------|-----:|------|
| 标量 `probe-…-device` wots 128f | 3365080 | 1× |
| 本探针批调度 | **3322365** | **≈1.013×**（省 **1.27%**） |

解读：16 轮（1 PRF + 15 F）串行深度稀释了砖块 ~1.7× 摊销；端到端仍有小幅正收益。

## 验证

```bash
cd ascendc-tests/probe-f205-slhdsa-shake-hash-batch
# E1
for b in 1 8 35; do SLH_BATCH=$b bash run.sh -r sim -v Ascend910B4; done
# E2/E3
SLH_PROBE=wots_leaf0 SLH_PARAM=128f bash run.sh -r cpu -v Ascend910B4
SLH_PROBE=wots_leaf0 SLH_PARAM=128f bash run.sh -r sim -v Ascend910B4
```
