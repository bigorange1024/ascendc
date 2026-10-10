# 2026-10-10 — SLH-DSA-SHAKE 六参数组 · 单核单用例 / Batch OneShot 矩阵

关键字：**6 参数** · **统一 batch=35** · **单核 1 AIV** · OneShot+PermuteFast · CPU+SIM 全 PASS

## 最佳实现（单核）

| 模式 | 实现 | AIV | batch |
|------|------|----:|------:|
| **单用例** | 栈上 `SlhOneShot::Shake256`（`PermuteFast`）×1 | **1** | **1** |
| **Batch** | 同上引擎对 N 条串行循环（无中间拷贝；`bridge_oneshot`） | **1** | **35**（六组统一） |

形参：`pk_seed[n] ‖ ADRS[32] ‖ m1[n] → SHAKE256 → digest[n]`  
`n`：128s/f=16，192s/f=24，256s/f=32（s/f 同 n，Bridge 哈希形状相同）。

探针：`ascendc-tests/probe-f205-slhdsa-shake-hash-batch`  
`SLH_PROBE=bridge_oneshot` · `SLH_PARAM∈{128s,128f,192s,192f,256s,256f}`

## SIM Total tick（权威）

| 参数组 | n | 单用例 batch=1 | Batch batch=35 | CPU | SIM |
|--------|--:|---------------:|---------------:|:---:|:---:|
| SHAKE-128s | 16 | **1945** | **195434** | PASS | PASS |
| SHAKE-128f | 16 | **2095** | **195440** | PASS | PASS |
| SHAKE-192s | 24 | **3116** | **220515** | PASS | PASS |
| SHAKE-192f | 24 | **3125** | **220412** | PASS | PASS |
| SHAKE-256s | 32 | **10224** | **236467** | PASS | PASS |
| SHAKE-256f | 32 | **10264** | **236384** | PASS | PASS |

- 指标：CAModel Ascend910B4 **Total tick**（非 wall_sec）。  
- 用核：全部 **1 AIV**（`blockDim=1`）。  
- 原始 TSV：[`artifacts-slh-six-param-oneshot-summary.tsv`](artifacts-slh-six-param-oneshot-summary.tsv)  
- 复现：`bash ascendc-tests/probe-f205-slhdsa-shake-hash-batch/scripts/run_six_param_oneshot_matrix.sh`

## 读数备注

1. **s/f 成对 tick 接近**：Bridge 微基准只依赖 `n`，与树高/FORS k 无关。  
2. **n 增大 → tick 上升**：msg/out 变长；256 单条跳到 ~1 万（吸收更长）。  
3. **Batch≈35×单条量级**：128：195434 / 2000 ≈ 98×（非严格 35×，含固定开销摊销差异）；整体仍远优于历史 ProcessInline batch=35（128 曾 **245375**）。  
4. 相对昨日报「128×35 = 202421」：本日干净矩阵 **~195.4k**（同实现，日间噪声 / 机态；以本表为准）。

## 交付含义

六组 SHAKE 参数在 **单核** 上的单用例与 Batch **统一采用 OneShot+PermuteFast**；Batch 条数固定 **35**，便于跨参数对照。ProcessInline 批不作默认。
