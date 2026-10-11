# 2026-10-11 — SLH-DSA SHAKE/SHA2 六参数 stable 矩阵

关键字：**stable** · **六参数** · SHAKE+SHA2 · KeyGen/Sign/Verify · MULTI_INST · CPU 72/72 · NPU MI=1 · fullchip

## 范围

| 项 | 值 |
|----|-----|
| 树 | `examples/stable/slh-dsa/{shake,sha2}/slh-dsa-*-{128s,128f,192s,192f,256s,256f}/aiv/stable-*` |
| 数量 | 2 族 × 6 参数 × 3 算子 = **36** |
| 晋级源 | `probe-f205-slhdsa-{shake,sha2}-device` |
| 语义 | `blockDim=N`；每 AIV 1 份完整用例；meta@32 |

## 正确性

| 阶 | 结果 |
|----|------|
| CPU `MULTI_INST∈{1,2}` × 36 | **72/72 PASS**（见 `/opt/cursor/artifacts/slh_all_cpu/summary.tsv`） |
| NPU `MULTI_INST=1` × 36 | **36/36 PASS**（`slh_all_npu_mi1_20261011T080326Z`） |
| NPU lean N∈{1,40} | 采数中（`slh_fullchip_all_20261011T082616Z` → shake then sha2） |

## 目录地图

```
examples/stable/slh-dsa/
├── shake/slh-dsa-shake-{128s,128f,192s,192f,256s,256f}/aiv/stable-fips205-slhdsa-{keygen,sign,verify}-aiv-*
└── sha2/slh-dsa-sha2-{128s,128f,192s,192f,256s,256f}/aiv/stable-fips205-slhdsa-{keygen,sign,verify}-aiv-*
```

## 复现

```bash
# CPU
cd examples/stable/slh-dsa/sha2/slh-dsa-sha2-256f/aiv/stable-fips205-slhdsa-verify-aiv-256f
MULTI_INST=2 bash run.sh -r cpu -v Ascend910B4

# NPU fullchip
HASH=shake bash scripts/hidevlab/slhdsa_aiv_fullchip_taskdur.sh
HASH=sha2  bash scripts/hidevlab/slhdsa_aiv_fullchip_taskdur.sh
```
