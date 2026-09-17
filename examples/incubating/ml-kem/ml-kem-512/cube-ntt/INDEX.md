# cube-ntt — ML-KEM-512 Ops12 全链（Cube / MIX）

上级：[../INDEX.md](../INDEX.md)  
参数组：FIPS 203 **ML-KEM-512**（k=2, η1=3, η2=2, du=10, dv=4）。  
模板：`ml-kem-1024/cube-ntt/*-cube-ntt-k4`（结构/launch）；参数对照 playbook + frozen 尺寸/η（勿解冻）。  
对照路线：[../aiv-ntt/](../aiv-ntt/)

自包含：除 `library/shared/` 与仓库 `scripts/` CANN 壳外，依赖均在本 `exp-*` 目录。

| 算子 | 目录 | customspec |
|------|------|------------|
| Alg.13 PKE KeyGen | [exp-fips203-mlkem-pke-keygen-cube-ntt-k2](exp-fips203-mlkem-pke-keygen-cube-ntt-k2/) | [tex](exp-fips203-mlkem-pke-keygen-cube-ntt-k2/exp-fips203-mlkem-pke-keygen-cube-ntt-k2-实现方案-customspec.tex) |
| Alg.14 Encrypt | [exp-fips203-mlkem-pke-encrypt-cube-ntt-k2](exp-fips203-mlkem-pke-encrypt-cube-ntt-k2/) | [tex](exp-fips203-mlkem-pke-encrypt-cube-ntt-k2/exp-fips203-mlkem-pke-encrypt-cube-ntt-k2-实现方案-customspec.tex) |
| Alg.15 Decrypt | [exp-fips203-mlkem-pke-decrypt-cube-ntt-k2](exp-fips203-mlkem-pke-decrypt-cube-ntt-k2/) | [tex](exp-fips203-mlkem-pke-decrypt-cube-ntt-k2/exp-fips203-mlkem-pke-decrypt-cube-ntt-k2-实现方案-customspec.tex) |
| Alg.16 KEM KeyGen | [exp-fips203-mlkem-kem-keygen-cube-ntt-k2](exp-fips203-mlkem-kem-keygen-cube-ntt-k2/) | [tex](exp-fips203-mlkem-kem-keygen-cube-ntt-k2/exp-fips203-mlkem-kem-keygen-cube-ntt-k2-实现方案-customspec.tex) |
| Alg.17 Encaps | [exp-fips203-mlkem-kem-encaps-cube-ntt-k2](exp-fips203-mlkem-kem-encaps-cube-ntt-k2/) | [tex](exp-fips203-mlkem-kem-encaps-cube-ntt-k2/exp-fips203-mlkem-kem-encaps-cube-ntt-k2-实现方案-customspec.tex) |
| Alg.18 Decaps | [exp-fips203-mlkem-kem-decaps-cube-ntt-k2](exp-fips203-mlkem-kem-decaps-cube-ntt-k2/) | [tex](exp-fips203-mlkem-kem-decaps-cube-ntt-k2/exp-fips203-mlkem-kem-decaps-cube-ntt-k2-实现方案-customspec.tex) |

```bash
cd <exp> && bash run.sh -r cpu -v Ascend910B4
SIM_DIRECT=1 bash run.sh -r sim -v Ascend910B4
```

**派生状态（Agent A）**：结构已从 1024 cube-ntt-k4 复制并完成 k/尺寸/η/du-dv/gen_data 机械改写；**未跑** `run.sh`/SIM/NPU（主控顺序测）。已知 HOTSPOT 见各 `STATUS.md`。
