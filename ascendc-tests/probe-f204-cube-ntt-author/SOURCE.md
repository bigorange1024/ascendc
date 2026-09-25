# SOURCE — cube-ntt（ML-DSA 抽离）

| 项 | 值 |
|----|-----|
| 上游包 | `thirdparty/cann-ntt`（OpenI `serial2007/cann-ntt`） |
| 抽离日 | 2026-09-25 |
| 参数 | N=256 · q=8380417 · ML-DSA-44/65/87 共用 NTT |
| 本用例 | `ascendc-tests/probe-f204-cube-ntt-author/`（自包含，不链 thirdparty） |

上游验收入口参考：`ntt/scripts/dsa_entry.sh`（本探针不调用该脚本）。
