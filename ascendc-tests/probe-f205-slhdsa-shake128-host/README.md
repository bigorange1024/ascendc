# probe-f205-slhdsa-shake128-host

**角色：实验用例（非交付算子）**

FIPS 205 **SLH-DSA-SHAKE-128s / 128f** Host 实验：用已有 liboqs + SHAKE 路径做 KeyGen/Sign/Verify smoke。  
**不做** AscendC 内核、`examples/` incubating/stable、性能卡或交付晋级。

| 项 | 值 |
|----|-----|
| 类型 | `ascendc-tests` 临时实验探针 |
| CT（方法论台账） | `T-SLHDSA-SHAKE-128-HOST`（`permit=DENIED`） |
| 环境 | CPU Host；需已 build 的 `thirdparty/liboqs` |
| 明确不做 | Device / SIM / NPU / `examples/` / 自研 WOTS+ 交付 |

```bash
bash ascendc-tests/probe-f205-slhdsa-shake128-host/run.sh
```

期望：`PASS SLH_DSA_PURE_SHAKE_128S` · `PASS SLH_DSA_PURE_SHAKE_128F` · `STATUS: PASS`。
