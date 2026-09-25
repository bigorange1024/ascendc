# probe-f204-aiv-ntt-sample-keygen

**路线**：`T-MLDSA-87-KEYGEN` · **route=aiv-ntt**（命名锁定；本探针本身为 Host 采样）  
**能力**：`C-DSA-SAMPLE-KEYGEN`  
**范围**：ML-DSA-87 **ExpandS**（`s1`/`s2`，η=2，`(k,ℓ)=(8,7)`）；**无** AscendC kernel、**无** `examples/`、**无** ExpandA  

**共享库**：[`library/shared/f204_sample_keygen/`](../../library/shared/f204_sample_keygen/)

## 跑

```bash
bash run.sh
```

依赖：`g++`、`python3`、`thirdparty/tiny_sha3`（仅编译期编入；不链 liboqs 运行时）。

## 验收

| 项 | 期望 |
|----|------|
| `golden_sample_keygen.py` | PASS（hashlib SHAKE256） |
| `test_sample_keygen_host` | PASS（与 Python 向量逐系数一致；界 ∈ [-2,2]） |

非目标：设备采样核、ExpandA、pk/sk 打包、整包 KeyGen。
