# aiv-ntt — ML-KEM-768 Ops12 全链（纯 AIV）

上级：[../INDEX.md](../INDEX.md)  
参数组：FIPS 203 **ML-KEM-768**（k=3，η1=η2=2，du=10，dv=4）。  
模板：`ml-kem-1024/aiv-ntt/*-aiv-ntt-k4`（结构/launch）；**勿**从 frozen 抄实现。  
对照路线：[../cube-ntt/](../cube-ntt/)

自包含：除 `library/shared/` 与仓库 `scripts/` CANN 壳外，依赖均在本 `exp-*` 目录。

| 算子 | 目录 | customspec | 状态 |
|------|------|------------|------|
| Alg.13 PKE KeyGen | [exp-fips203-mlkem-pke-keygen-aiv-ntt-k3](exp-fips203-mlkem-pke-keygen-aiv-ntt-k3/) | [pdf](exp-fips203-mlkem-pke-keygen-aiv-ntt-k3/exp-fips203-mlkem-pke-keygen-aiv-ntt-k3-实现方案-customspec.pdf) | 派生中（未跑测） |
| Alg.14 Encrypt | [exp-fips203-mlkem-pke-encrypt-aiv-ntt-k3](exp-fips203-mlkem-pke-encrypt-aiv-ntt-k3/) | [pdf](exp-fips203-mlkem-pke-encrypt-aiv-ntt-k3/exp-fips203-mlkem-pke-encrypt-aiv-ntt-k3-实现方案-customspec.pdf) | 派生中（未跑测） |
| Alg.15 Decrypt | [exp-fips203-mlkem-pke-decrypt-aiv-ntt-k3](exp-fips203-mlkem-pke-decrypt-aiv-ntt-k3/) | [pdf](exp-fips203-mlkem-pke-decrypt-aiv-ntt-k3/exp-fips203-mlkem-pke-decrypt-aiv-ntt-k3-实现方案-customspec.pdf) | 派生中（未跑测） |
| Alg.16 KEM KeyGen | [exp-fips203-mlkem-kem-keygen-aiv-ntt-k3](exp-fips203-mlkem-kem-keygen-aiv-ntt-k3/) | [pdf](exp-fips203-mlkem-kem-keygen-aiv-ntt-k3/exp-fips203-mlkem-kem-keygen-aiv-ntt-k3-实现方案-customspec.pdf) | 派生中（未跑测） |
| Alg.17 Encaps | [exp-fips203-mlkem-kem-encaps-aiv-ntt-k3](exp-fips203-mlkem-kem-encaps-aiv-ntt-k3/) | [pdf](exp-fips203-mlkem-kem-encaps-aiv-ntt-k3/exp-fips203-mlkem-kem-encaps-aiv-ntt-k3-实现方案-customspec.pdf) | 派生中（未跑测） |
| Alg.18 Decaps | [exp-fips203-mlkem-kem-decaps-aiv-ntt-k3](exp-fips203-mlkem-kem-decaps-aiv-ntt-k3/) | [pdf](exp-fips203-mlkem-kem-decaps-aiv-ntt-k3/exp-fips203-mlkem-kem-decaps-aiv-ntt-k3-实现方案-customspec.pdf) | 派生中（未跑测） |

```bash
# 主控验收（本 Agent 未跑）
cd <exp> && bash run.sh -r cpu -v Ascend910B4
SIM_DIRECT=1 bash run.sh -r sim -v Ascend910B4
```
