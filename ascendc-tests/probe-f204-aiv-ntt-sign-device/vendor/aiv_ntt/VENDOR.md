# vendor/aiv_ntt — C-DSA-AIV-NTT 正向自包含抽离

| 项 | 值 |
|----|-----|
| 来源 | `ascendc-tests/probe-f204-aiv-ntt-author/`（上游 Drive `aiv-ntt` ML-DSA） |
| 资产 | `generated/constants.hpp` · `generated/tables.hpp` · `include/modular.hpp` · `kDsaRoots.bin` · `kDsaPermutations.bin` |
| 能力 | **仅正向 NTT**（Gather + MlDsaFold23 lazy）；**无 INTT** |
| 用途 | Sign_internal Device S4：`SIGN_NTT=aiv` 替换标量 `NttInPlace` |

**禁止**运行时依赖 `thirdparty/aiv-ntt`。刷新时从 author 探针再拷贝并核对 `SELF_CONTAINED`。
