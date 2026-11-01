# 2026-10-19 · SLH-DSA stable 合入 `BATCH_INST`

## 动机

FIPS 205 批处理非主线；把 incubating 已验收的端到端 `MULTI_INST×BATCH_INST` 契约合入 `examples/stable/`，默认 `K=1` 行为与原单用例对齐，收尾后转 FIPS 203/204。

## 范围

- HASH∈{shake,sha2} × 六参数 × {keygen,sign,verify} = **36** 棵 `stable-fips205-*`
- 合入：`main.cpp` / kernel / `gen_data.py` / `verify_result.py` / `run.sh`；SHAKE 另含 `slh_sign_batch_k.hpp` 与 `slh_shake_keygen.hpp` 批头
- 脚本默认 `TREE=stable`（可 `TREE=incubating` 回落）：`slhdsa_batch_*`

## 口径（不变）

| 系列 | K>1 行为 |
|------|----------|
| SHAKE-128* | 跨槽 Hash 批 |
| SHAKE-192/256、SHA2 | 核内串行槽 |

## CPU 冒烟（本机 · 无 NPU）

stamp：`/opt/cursor/artifacts/slh_stable_batch_cpu_smoke_20261019T024100Z` · **11/11 PASS**

| 树 | N×K |
|----|-----|
| shake-128f KG/Sign/Ver | 1×1、1×8 |
| sha2-128f Sign/Ver | 1×1、1×8 |
| shake-192f Ver | 1×2 |

NPU 全参数复测：**108/108 PASS**（2026-10-19 CANNLab）— 见 [`2026-10-19-SLH-DSA-stable-BATCH_INST-NPU复测.md`](2026-10-19-SLH-DSA-stable-BATCH_INST-NPU复测.md)。

## 主表

`qa/pqc_operators_perf_910B3.md` §7/§8 表 B 仍保留 2026-10-15 矩阵作对照；stable 同日 msprof 复测已绿，读数与表 B 同量级（128\* 约 1.12–1.24×）。
