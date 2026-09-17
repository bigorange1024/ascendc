# ml-kem-768 / cube-ntt — Ops12 六算子（Cube / MIX）

上级：[../INDEX.md](../INDEX.md)  
参数组：FIPS 203 **ML-KEM-768**（k=3，η₁=η₂=2，dᵤ=10，dᵥ=4）。  
模板：[`ml-kem-1024/cube-ntt/`](../../ml-kem-1024/cube-ntt/)；参数对照：`examples/frozen/frozen-exp-mlkem-768-incubating/`（只读）。  
对照路线：[../aiv-ntt/](../aiv-ntt/)  
Playbook：[`docs/engineering/ops12-derive-512-768-playbook.md`](../../../../../docs/engineering/ops12-derive-512-768-playbook.md)

自包含：除 `library/shared/` 与仓库 `scripts/` CANN 壳外，依赖均在本 `exp-*` 目录。

| 算子 | 目录 | customspec | 状态 |
|------|------|------------|------|
| Alg.13 PKE KeyGen | [exp-fips203-mlkem-pke-keygen-cube-ntt-k3](exp-fips203-mlkem-pke-keygen-cube-ntt-k3/) | [tex](exp-fips203-mlkem-pke-keygen-cube-ntt-k3/exp-fips203-mlkem-pke-keygen-cube-ntt-k3-实现方案-customspec.tex) | 派生脚手架 |
| Alg.14 Encrypt | [exp-fips203-mlkem-pke-encrypt-cube-ntt-k3](exp-fips203-mlkem-pke-encrypt-cube-ntt-k3/) | [tex](exp-fips203-mlkem-pke-encrypt-cube-ntt-k3/exp-fips203-mlkem-pke-encrypt-cube-ntt-k3-实现方案-customspec.tex) | 派生脚手架 |
| Alg.15 Decrypt | [exp-fips203-mlkem-pke-decrypt-cube-ntt-k3](exp-fips203-mlkem-pke-decrypt-cube-ntt-k3/) | [tex](exp-fips203-mlkem-pke-decrypt-cube-ntt-k3/exp-fips203-mlkem-pke-decrypt-cube-ntt-k3-实现方案-customspec.tex) | 派生脚手架 |
| Alg.16 KEM KeyGen | [exp-fips203-mlkem-kem-keygen-cube-ntt-k3](exp-fips203-mlkem-kem-keygen-cube-ntt-k3/) | [tex](exp-fips203-mlkem-kem-keygen-cube-ntt-k3/exp-fips203-mlkem-kem-keygen-cube-ntt-k3-实现方案-customspec.tex) | 派生脚手架 |
| Alg.17 Encaps | [exp-fips203-mlkem-kem-encaps-cube-ntt-k3](exp-fips203-mlkem-kem-encaps-cube-ntt-k3/) | [tex](exp-fips203-mlkem-kem-encaps-cube-ntt-k3/exp-fips203-mlkem-kem-encaps-cube-ntt-k3-实现方案-customspec.tex) | 派生脚手架 |
| Alg.18 Decaps | [exp-fips203-mlkem-kem-decaps-cube-ntt-k3](exp-fips203-mlkem-kem-decaps-cube-ntt-k3/) | [tex](exp-fips203-mlkem-kem-decaps-cube-ntt-k3/exp-fips203-mlkem-kem-decaps-cube-ntt-k3-实现方案-customspec.tex) | 派生脚手架 |

I/O 字节（FIPS 203 / liboqs）：ek=1184，dk_pke=1152，dk_kem=2400，c=1088；Â = k² = 9 SampleNTT。

```bash
# 验收由主控顺序跑；本派生轮次未执行 run.sh
cd <exp> && bash run.sh -r cpu -v Ascend910B4
SIM_DIRECT=1 bash run.sh -r sim -v Ascend910B4
```
