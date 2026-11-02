# vendor/aiv_ntt — C-DSA-AIV-NTT 正向 + C-DSA-AIV-INTT 自包含抽离

| 项 | 值 |
|----|-----|
| 正向来源 | `probe-f204-aiv-ntt-author/`（上游 Drive `aiv-ntt` ML-DSA） |
| INTT 来源 | `probe-f204-aiv-ntt-intt-gather/`（Gather GS + 末层融 f=41978） |
| 本探针拷贝自 | `probe-f204-aiv-ntt-sign-device-65/vendor`（MODE=3；q/n 与参数集无关） |
| 正向资产 | `generated/constants.hpp` · `generated/tables.hpp` · `include/modular.hpp` · `kDsaRoots.bin` · `kDsaPermutations.bin` |
| INTT 资产 | `generated/intt_tables.hpp`（`kInttRoots` / `kInttScaleF` / `kInttPermutations`） |
| 能力 | **正向 NTT** + **INTT（融末乘 · 无独立 N-pass）** |
| 用途 | Verify_internal Device：`VERIFY_NTT=aiv` 替换标量 `NttInPlace` / `InvNttToMont`；默认再融 UseHint（E2） |

**禁止**运行时依赖 `thirdparty/aiv-ntt`。刷新时各自从 author / intt-gather 或 65 Sign Device vendor 再拷贝并核对 `SELF_CONTAINED`。
