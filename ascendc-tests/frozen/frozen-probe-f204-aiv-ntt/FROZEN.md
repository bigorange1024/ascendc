# ⛔ 已冻结（2026-09-25）

**原路径**：`ascendc-tests/probe-f204-aiv-ntt/`  
**随冻共享**：`library/shared/f204_ntt/` → `_archived_shared/f204_ntt/`  
**继任活跃探针**：[`probe-f204-aiv-ntt-author`](../../probe-f204-aiv-ntt-author/)（`thirdparty/aiv-ntt` ML-DSA 抽离）

## 冻结原因

| 类别 | 说明 |
|------|------|
| **用户判决** | 用原作者代码；本仓改造**冻结且不作为能力** |
| **性能** | 同契约 SIM：本仓 **97584** vs author **14815**（≈6.6×） |
| **路线** | 原位 CT 标量壳（F203 aiv 改造）不进入 `C-DSA-NTT` 证据与 `library/shared` |

## 不作为能力

- **禁止**将本目录或 `_archived_shared/f204_ntt` 标为 `C-DSA-NTT` 证据 / 权威 / 上游
- **禁止** fork 回 `ascendc-tests/` 活跃层或 `library/shared/`
- **禁止**跑 CI

## 仍可读对照

- SIM 对照数字与「为何弃用标量 CT 壳」的历史
- Host `ntt_host.hpp` 仅作归档语义对照（非交付）

**勿 fork、勿跑 CI。**
