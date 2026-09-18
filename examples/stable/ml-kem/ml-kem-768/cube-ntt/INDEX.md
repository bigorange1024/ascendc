# cube-ntt — ML-KEM-768 Ops12 定型（Cube / MIX）

上级：[../INDEX.md](../INDEX.md)  
参数组：FIPS 203 **ML-KEM-768**（k=3）。  
对照路线：[../aiv-ntt/](../aiv-ntt/)  
晋级源：[`../../../incubating/ml-kem/ml-kem-768/cube-ntt/`](../../../incubating/ml-kem/ml-kem-768/cube-ntt/)（2026-09-18 `#交付#`）

自包含：除 `library/shared/` 与仓库 `scripts/` CANN 壳外，依赖均在本 `stable-*` 目录。

| 算子 | 目录 | customspec | baseline-registry |
|------|------|------------|-------------------|
| Alg.13 PKE KeyGen | [stable-fips203-mlkem-pke-keygen-cube-ntt-k3](stable-fips203-mlkem-pke-keygen-cube-ntt-k3/) | [pdf](stable-fips203-mlkem-pke-keygen-cube-ntt-k3/stable-fips203-mlkem-pke-keygen-cube-ntt-k3-实现方案-customspec.pdf) | [registry](../../../../../docs/specs/fips203-mlkem768-pke-keygen-baseline-registry.md) |
| Alg.14 Encrypt | [stable-fips203-mlkem-pke-encrypt-cube-ntt-k3](stable-fips203-mlkem-pke-encrypt-cube-ntt-k3/) | [pdf](stable-fips203-mlkem-pke-encrypt-cube-ntt-k3/stable-fips203-mlkem-pke-encrypt-cube-ntt-k3-实现方案-customspec.pdf) | [registry](../../../../../docs/specs/fips203-mlkem768-pke-encrypt-baseline-registry.md) |
| Alg.15 Decrypt | [stable-fips203-mlkem-pke-decrypt-cube-ntt-k3](stable-fips203-mlkem-pke-decrypt-cube-ntt-k3/) | [pdf](stable-fips203-mlkem-pke-decrypt-cube-ntt-k3/stable-fips203-mlkem-pke-decrypt-cube-ntt-k3-实现方案-customspec.pdf) | [registry](../../../../../docs/specs/fips203-mlkem768-pke-decrypt-baseline-registry.md) |
| Alg.16 KEM KeyGen | [stable-fips203-mlkem-kem-keygen-cube-ntt-k3](stable-fips203-mlkem-kem-keygen-cube-ntt-k3/) | [pdf](stable-fips203-mlkem-kem-keygen-cube-ntt-k3/stable-fips203-mlkem-kem-keygen-cube-ntt-k3-实现方案-customspec.pdf) | [registry](../../../../../docs/specs/fips203-mlkem768-kem-keygen-baseline-registry.md) |
| Alg.17 Encaps | [stable-fips203-mlkem-kem-encaps-cube-ntt-k3](stable-fips203-mlkem-kem-encaps-cube-ntt-k3/) | [pdf](stable-fips203-mlkem-kem-encaps-cube-ntt-k3/stable-fips203-mlkem-kem-encaps-cube-ntt-k3-实现方案-customspec.pdf) | [registry](../../../../../docs/specs/fips203-mlkem768-kem-encaps-baseline-registry.md) |
| Alg.18 Decaps | [stable-fips203-mlkem-kem-decaps-cube-ntt-k3](stable-fips203-mlkem-kem-decaps-cube-ntt-k3/) | [pdf](stable-fips203-mlkem-kem-decaps-cube-ntt-k3/stable-fips203-mlkem-kem-decaps-cube-ntt-k3-实现方案-customspec.pdf) | [registry](../../../../../docs/specs/fips203-mlkem768-kem-decaps-baseline-registry.md) |

```bash
cd <stable-*> && SIM_DIRECT=1 bash run.sh -r sim -v Ascend910B4
# KEM roundtrip：
MLKEM_PARAM=768 \
KEYGEN_DIR=…/stable-…-kem-keygen-cube-ntt-k3 \
ENCAPS_DIR=…/stable-…-kem-encaps-cube-ntt-k3 \
DECAPS_DIR=…/stable-…-kem-decaps-cube-ntt-k3 \
CPU_TRIALS=1 SIM_TRIALS=1 NPU_TRIALS=0 \
bash scripts/stable_kem_liboqs_roundtrip.sh
```
