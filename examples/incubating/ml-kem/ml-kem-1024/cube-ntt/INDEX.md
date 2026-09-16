# cube-ntt — ML-KEM-1024 Ops12 全链（Cube / MIX）

上级：[../INDEX.md](../INDEX.md)  
参数组：FIPS 203 **ML-KEM-1024**（k=4）。  
对照路线：[../aiv-ntt/](../aiv-ntt/)

自包含：除 `library/shared/` 与仓库 `scripts/` CANN 壳外，依赖均在本 `exp-*` 目录。

| 算子 | 目录 | customspec |
|------|------|------------|
| Alg.13 PKE KeyGen | [exp-fips203-mlkem-pke-keygen-cube-ntt-k4](exp-fips203-mlkem-pke-keygen-cube-ntt-k4/) | [pdf](exp-fips203-mlkem-pke-keygen-cube-ntt-k4/exp-fips203-mlkem-pke-keygen-cube-ntt-k4-实现方案-customspec.pdf) |
| Alg.14 Encrypt | [exp-fips203-mlkem-pke-encrypt-cube-ntt-k4](exp-fips203-mlkem-pke-encrypt-cube-ntt-k4/) | [pdf](exp-fips203-mlkem-pke-encrypt-cube-ntt-k4/exp-fips203-mlkem-pke-encrypt-cube-ntt-k4-实现方案-customspec.pdf) |
| Alg.15 Decrypt | [exp-fips203-mlkem-pke-decrypt-cube-ntt-k4](exp-fips203-mlkem-pke-decrypt-cube-ntt-k4/) | [pdf](exp-fips203-mlkem-pke-decrypt-cube-ntt-k4/exp-fips203-mlkem-pke-decrypt-cube-ntt-k4-实现方案-customspec.pdf) |
| Alg.16 KEM KeyGen | [exp-fips203-mlkem-kem-keygen-cube-ntt-k4](exp-fips203-mlkem-kem-keygen-cube-ntt-k4/) | [pdf](exp-fips203-mlkem-kem-keygen-cube-ntt-k4/exp-fips203-mlkem-kem-keygen-cube-ntt-k4-实现方案-customspec.pdf) |
| Alg.17 Encaps | [exp-fips203-mlkem-kem-encaps-cube-ntt-k4](exp-fips203-mlkem-kem-encaps-cube-ntt-k4/) | [pdf](exp-fips203-mlkem-kem-encaps-cube-ntt-k4/exp-fips203-mlkem-kem-encaps-cube-ntt-k4-实现方案-customspec.pdf) |
| Alg.18 Decaps | [exp-fips203-mlkem-kem-decaps-cube-ntt-k4](exp-fips203-mlkem-kem-decaps-cube-ntt-k4/) | [pdf](exp-fips203-mlkem-kem-decaps-cube-ntt-k4/exp-fips203-mlkem-kem-decaps-cube-ntt-k4-实现方案-customspec.pdf) |

```bash
cd <exp> && bash run.sh -r cpu -v Ascend910B4
SIM_DIRECT=1 bash run.sh -r sim -v Ascend910B4
```
