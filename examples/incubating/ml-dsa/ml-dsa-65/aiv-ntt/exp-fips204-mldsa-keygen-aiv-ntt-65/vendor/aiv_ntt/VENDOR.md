# vendor/aiv_ntt — C-DSA-AIV-NTT / C-DSA-AIV-INTT 抽离（KeyGen Device）

| 项 | 值 |
|----|-----|
| 正向 | `probe-f204-aiv-ntt-author/` → `generated/tables.hpp` |
| INTT | `probe-f204-aiv-ntt-intt-gather/` → `generated/intt_tables.hpp` |
| 用途 | KeyGen_internal Device：替换标量 `NttInPlace` / `InvNttToMont` |

禁止运行时依赖 `thirdparty/aiv-ntt`。
