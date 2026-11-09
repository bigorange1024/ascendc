# Encaps-768 单 AIV 加速 · 战役知识库

**刷新**：2026-11-09 · **R-u PASS → 申请 P3-S（e2e≈+31% / basemul 砖块≈+93%）**

---

## 终态一句话

ΣTD₀=**834.602 µs** → 终态 Tfull≈**573 µs**（中位 **573.191**）。  
**e2e≈+31.3%**；û 内 basemul 子段 **172.8→12.7 µs（≈+92.6%）**。  
功能 liboqs **PASS**。终态宏：`R_U_BASEMUL_VF=1`（默认开）；R01/R03=0；保留 H01/H02 + B02 乘性 Barrett。

关键：R03 失败是因为 **Montgomery VF 直挂**；R-u 按标量契约做 **普通域 Barrett packed VF** 即通。

---

## 实验台账

| 刀 | 结果 | 含义 |
|----|------|------|
| B00 | ΣTD₀=834.602 | → B01 |
| B01 | û≈53% > 哈希≈30% | → R03 |
| R03 | Mont basemul 对拍 FAIL | → R01 |
| R01/R01b | Keccak 挂接无砖块正收益 | → H |
| H01/H02 | 壳≈噪声 | H-EXHAUST |
| B02 | û 切开；Barrett `%=`→乘性；e2e≈+2.5% | → R-u |
| **R-u** | Barrett packed VF；VERIFY PASS；**e2e≈+31%** | → **P3-S** |

### R-u 数字

| 项 | 基线 | R-u |
|----|------|-----|
| Tfull | 834.602 | **573.191** / 572.551 / 573.706 |
| e2e Δ% | — | **≈+31.3%** |
| basemul 子段 | 172.751 | **12.724**（u2−u1） |
| brick Δ% | — | **≈+92.6%** |

证据：`runs/r-u-20261109T/`、`runs/p3s-20261109T/`。

---

## 已证伪 / 新知

- 证伪：Mont `MlKemBaseMulReg` 直挂本核；Keccak 挂 SampleNTT 穿透；壳 PIPE 可观墙  
- **新知**：û/basemul 才是单 AIV Encaps 主墙；**布局对齐的 Barrett VF** 可同时过对拍与大幅降 ΣTD  

---

## 路线退出态

| 路线 | 状态 |
|------|------|
| H | EXHAUST |
| R-Keccak | EXHAUST |
| R-basemul Mont 直挂 | FAIL |
| B-û | PASS 贡献（B02） |
| R-u Barrett VF | **PASS ≥10%/20%** |
