# ML-DSA Sign · 公平 κ=1 对照（44 vs 65）

**日期**：2026-10-01  
**目的**：排除拒绝采样轮数运气后，比较 Device Sign 性能是否仍「44 慢于 65」。  
**范围**：Cloud CPU + SIM_DIRECT；**不含** NPU 多次平均（用户：上实机后再说）。

---

## 1. 一句话结论

选 **Sign 拒绝采样各 1 轮（κ=1）** 的 ACVP 向量后：

| 口径 | 44 | 65 | 44/65 |
|------|---:|---:|------:|
| CPU wall_sec | **20.905** | **30.461** | **0.69×** |
| SIM Total tick | **2598761** | **4465126** | **0.58×** |
| ExpandA polys (=k·ℓ·κ) | 16 | 30 | 0.53× |

→ **κ 对齐后 44 明显快于 65**，与「ExpandA 规模 k×ℓ：16 vs 30」一致。  
先前「44 慢」是因为默认向量 **44 κ=3 vs 65 κ=1**（ExpandA 单元格 48 vs 30），不是参数组本身。

**ExpandA 内 `RejNTTPoly` 系数拒绝**：两粒种子每 poly 都恰好 **5** 个 SHAKE128 rate（理论下限），拒绝次数极少（44:6 / 65:8）——**不是**本组不公平来源。

---

## 2. 向量选取（一次通过 Sign 拒绝采样）

| 参数组 | ACVP | tcId | κ（扫描） | Device 确认 |
|--------|------|-----:|---------:|-------------|
| **44** | tg8 internal det | **108** | **1** | `[SIGN_PROFILE] rounds=1 rej_*=0 expandA_polys=16` |
| **65** | tg10 internal det | **136** | **1** | hist κ=1 + golden sig 对拍（Device 无 PROFILE 埋点） |

κ 直方图：`/opt/cursor/artifacts/acvp-sign-kappa-hist.json`  
44 同组其它 κ=1：`114,115,117`；65：`140,142,147`。

`gen_data.py` 支持 `ACVP_TC_ID=<tcId>` 覆盖默认首向量（默认行为不变）。

---

## 3. 实测

### 3.1 Device CPU

| | 44 tc108 | 65 tc136 |
|--|---------:|---------:|
| wall_sec | 20.905 | 30.461 |
| sig | OK 2420B | OK 3309B |
| 日志 | `sign-fair-k1-44-cpu.log` | `sign-fair-k1-65-cpu.log` |

对照：同探针 44 **tc106 κ=3** CPU wall ≈ **40.4 s**（约 2× κ=1）。

### 3.2 Device SIM

| | 44 tc108 κ=1 | 65 tc136 κ=1 | 44 tc106 κ=3（旧） |
|--|-------------:|-------------:|------------------:|
| Total tick | **2598761** | **4465126** | 6583614 |
| wall_sec | 372.2 | 662.0 | ~1196 |
| 日志 | `sign-fair-k1-44-sim.log` | `sign-fair-k1-65-sim.log` | wirev2 / profile |

归一化 `tick / (k·ℓ·κ)`：

| 44 κ=1 | 65 κ=1 | 44 κ=3（旧） |
|-------:|-------:|-------------:|
| 162423 | 148838 | 137159 |

→ 单元格级两边同级；**绝对值**由 ExpandA 次数主导。

### 3.3 ExpandA / RejNTTPoly（Alg.32 / Alg.30）

对 sk 前 32B 的 ρ 做与 Device 相同的 `nonce=(r<<8)+s` SHAKE128 拒绝采样统计：

| | polys | SHAKE blocks | coeff rejected | blocks/poly |
|--|------:|-------------:|---------------:|------------:|
| 44 tc108 | 16 | 80 | 6 | **5**（min） |
| 65 tc136 | 30 | 150 | 8 | **5**（min） |

证据：`/opt/cursor/artifacts/fair-k1-expandA-rejntt-stats.json`

---

## 4. 对瓶颈结论的修订

| 旧观察 | 公平 κ=1 后 |
|--------|-------------|
| SIM 44(658万) > 65(446万) | **44(260万) < 65(447万)** |
| 「44 Sign 不合理地慢」 | **运气：κ=3 vs κ=1**；对齐后合理 |
| 主瓶颈仍是？ | **仍是** Device rej 环内现场 ExpandA；κ>1 时被放大。P0 仍是缓存 Â |

---

## 5. 未做 / 以后

- NPU 多次平均：口径见 [`F204-ML-DSA-Sign-NPU多次平均与κ口径.md`](F204-ML-DSA-Sign-NPU多次平均与κ口径.md)（公平 κ=1 ×R + 多向量记 κ；**非**只对首向量循环）
- 多向量平均 κ 标定交付口径（P1）
- Device 缓存 Â 新 CT（须用户授权）

---

## 6. 产物清单

| 文件 | 内容 |
|------|------|
| `/opt/cursor/artifacts/sign-fair-k1-44-cpu.log` | 44 CPU · rounds=1 |
| `/opt/cursor/artifacts/sign-fair-k1-65-cpu.log` | 65 CPU |
| `/opt/cursor/artifacts/sign-fair-k1-44-sim.log` | 44 SIM tick 2598761 |
| `/opt/cursor/artifacts/sign-fair-k1-65-sim.log` | 65 SIM tick 4465126 |
| `/opt/cursor/artifacts/fair-k1-expandA-rejntt-stats.json` | RejNTTPoly 统计 |
| `/opt/cursor/artifacts/sign-fair-k1-summary.json` | 汇总 |
| `/opt/cursor/artifacts/acvp-sign-kappa-hist.json` | κ 扫描 |
