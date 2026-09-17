# ml-kem-512 / aiv-ntt — Ops12 六算子（派生自 1024 aiv-ntt-k4）

上级：[../INDEX.md](../INDEX.md)  
参数组：FIPS 203 **ML-KEM-512**（k=2，η1=3，η2=2，du=10，dv=4）。  
模板：[`../../../ml-kem-1024/aiv-ntt/`](../../../ml-kem-1024/aiv-ntt/)（结构/launch/NTT 路线）。  
参数对照：只读 [`examples/frozen/frozen-exp-mlkem-512-incubating/`](../../../../frozen/frozen-exp-mlkem-512-incubating/)（尺寸/η；不抄码）。

自包含：除 `library/shared/` 与仓库 `scripts/` CANN 壳外，依赖均在本 `exp-*` 目录。

| 算子 | 目录 | customspec | 状态 |
|------|------|------------|------|
| Alg.13 PKE KeyGen | [exp-fips203-mlkem-pke-keygen-aiv-ntt-k2](exp-fips203-mlkem-pke-keygen-aiv-ntt-k2/) | [pdf](exp-fips203-mlkem-pke-keygen-aiv-ntt-k2/exp-fips203-mlkem-pke-keygen-aiv-ntt-k2-实现方案-customspec.pdf) | 已派生；**未跑** CPU/SIM |
| Alg.14 Encrypt | [exp-fips203-mlkem-pke-encrypt-aiv-ntt-k2](exp-fips203-mlkem-pke-encrypt-aiv-ntt-k2/) | [pdf](exp-fips203-mlkem-pke-encrypt-aiv-ntt-k2/exp-fips203-mlkem-pke-encrypt-aiv-ntt-k2-实现方案-customspec.pdf) | 已派生；**未跑** CPU/SIM |
| Alg.15 Decrypt | [exp-fips203-mlkem-pke-decrypt-aiv-ntt-k2](exp-fips203-mlkem-pke-decrypt-aiv-ntt-k2/) | [pdf](exp-fips203-mlkem-pke-decrypt-aiv-ntt-k2/exp-fips203-mlkem-pke-decrypt-aiv-ntt-k2-实现方案-customspec.pdf) | 已派生；**未跑** CPU/SIM |
| Alg.16 KEM KeyGen | [exp-fips203-mlkem-kem-keygen-aiv-ntt-k2](exp-fips203-mlkem-kem-keygen-aiv-ntt-k2/) | [pdf](exp-fips203-mlkem-kem-keygen-aiv-ntt-k2/exp-fips203-mlkem-kem-keygen-aiv-ntt-k2-实现方案-customspec.pdf) | 已派生；**未跑** CPU/SIM |
| Alg.17 Encaps | [exp-fips203-mlkem-kem-encaps-aiv-ntt-k2](exp-fips203-mlkem-kem-encaps-aiv-ntt-k2/) | [pdf](exp-fips203-mlkem-kem-encaps-aiv-ntt-k2/exp-fips203-mlkem-kem-encaps-aiv-ntt-k2-实现方案-customspec.pdf) | 已派生；**未跑** CPU/SIM |
| Alg.18 Decaps | [exp-fips203-mlkem-kem-decaps-aiv-ntt-k2](exp-fips203-mlkem-kem-decaps-aiv-ntt-k2/) | [pdf](exp-fips203-mlkem-kem-decaps-aiv-ntt-k2/exp-fips203-mlkem-kem-decaps-aiv-ntt-k2-实现方案-customspec.pdf) | 已派生；**未跑** CPU/SIM |

```bash
# 主控顺序测（本 Agent 不做）
cd <exp> && bash run.sh -r cpu -v Ascend910B4
SIM_DIRECT=1 bash run.sh -r sim -v Ascend910B4
```
