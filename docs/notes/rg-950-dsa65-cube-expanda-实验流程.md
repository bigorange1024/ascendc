# ML-DSA-65 · Cube 双 AIV ExpandA · 实验流程（设计定稿）

**状态**：**B00+P01+B00d+H1 DONE** · **H1=P3-S** · 停等 Director FEEDBACK（是否 H2 / 扩 44·87 / 生产翻旗）  
**刷新**：2026-11-11  
**分工（本战役）**：推理/门禁 → **Claude Opus 5.5**；编程/上机 → **Cursor Auto**  
**探测**：explore subagent · **导演**：`claude-opus-5-5-high` Director  
**KB**：[`rg-950-dsa65-cube-expanda-kb.md`](rg-950-dsa65-cube-expanda-kb.md)

---

## 1. 核心结论（开刀前必读）

1. 单 AIV ExpandA 微优化（SHAKE VF / Â 缓存 / pointwise）已 **EXHAUST**，本战役 **禁止重开**。
2. 多 AIV / cube **切 ExpandA** 已上机验证：**H1=P3-S**（双 AIV 行分片 vs B00d）。
3. **用户硬约束**：全部计算 NPU 端到端；I/O 仅算法标准输入输出；**Â 为中间量，严禁 Host 读入/写出**。  
   → Host 预扩 `A_expand.bin` **不是**生产路径；B00 Host-Â 仅历史探针。  
   → **唯一合法优化对照 = B00d（设备 ExpandA 单 AIV）**。
4. 65 矩阵 **K×L=6×5=30 poly**；首刀行分片 AIV0 `rows[0,3)` / AIV1 `rows[3,6)`。
5. KEEP：**≥5% e2e vs B00d + VERIFY**；P3-S：**≥10% ∧ brick≥40%** → **H1 已满足**。
6. ~~不得~~再用「H1 是否快于 Host-Â B00」决定是否采用设备 ExpandA——设备 ExpandA **本来就是**要求路径。

---

## 2. 角色

| 角色 | 模型 | 职责 |
|------|------|------|
| **Director** | Opus 5.5 | 假设、TASK 卡、PRE-GATE、verdict、是否扩 44/87、禁改死路 |
| **Executor** | Cursor Auto | 按卡改开关、编译、VERIFY、3×msprof、写 summary；**不自创假设** |

交接：Director 发 TASK 卡 → Executor 回 `summary.txt` → Director 判 KEEP/FAIL。

---

## 3. 假设 H1（可证伪）— **已证实（P3-S）**

在 `stable-fips204-mldsa-sign-cube-ntt-65`（MI=1）上：

`ρ 可见 →（既有 Sync）→ 双 AIV 行分片 ExpandA → Flush → SyncAll → matvec`

相对 **B00d（设备 ExpandA 单 AIV）**：

- ExpandA 段降幅 **≥40%** → 实测 brick_reduction **47.67%**
- e2e ΣTD **≥5%**（P3-S 要 ≥10%）→ 实测 **15.41%**
- VERIFY PASS → 实测 PASS（Â 字节对拍 PASS）

---

## 4. 刀序

| 刀 | ID | 做什么 | 停点 / 实测 |
|----|-----|--------|-------------|
| 1 | **C-S65-A-B00** | Host-Â 生产基线 | DONE · 1606.83 µs |
| 2 | **C-S65-A-P01** | 量 ExpandA 份额 `S` | DONE · PASS_PRE_GATE · S_aiv=44.95% |
| 3 | **C-S65-A-B00d** | 单 AIV 设备 ExpandA | DONE · GO_H1 · 2375.273 µs |
| 4 | **C-S65-A-H1** | 双 AIV 行分片 | DONE · **P3-S** · 2009.291 µs |
| 5 | FEEDBACK | Director 判是否扩 44/87 或 H2（6 行 fan-out） | **待批** |

**载体**：  
`ascend950-tests/probe-stable-ops-950/ml-dsa/ml-dsa-65/cube-ntt/stable-fips204-mldsa-sign-cube-ntt-65/`

**指标**：`CUBE_SIGMA_TD`（MI=1）；禁混 ops/s。

---

## 5. 成功/失败（一次定死）

| Verdict | 条件 | H1 |
|---------|------|-----|
| **KEEP** | e2e≥5% vs B00d ∧ VERIFY | 满足 |
| **P3-S** | e2e≥10% ∧ brick≥40% ∧ VERIFY | **命中** |
| **KEEP_PARTIAL** | 3–5% 或仅段优 | — |
| **FAIL_PRE_GATE** | P01 `S<12%` | 未触发 |
| **FAIL_NO_GAIN** | 段优但 e2e<3% | 未触发 |
| **BLOCKED** | Sync 挂死 / 卡异常 / 写出通路红且修不动 | attempt1 曾 BLOCKED，已修 |

**作废旧条**：`ΣTD(H1)≤ΣTD(B00_hostA) 才翻设备 ExpandA` —— 与用户硬约束冲突，已作废。  
生产/结案路径 = **NPU 端到端设备 ExpandA**（H1 已对 B00d 证明加速）；Host-Â 禁止作为默认或否决依据。

---

## 6. Executor 禁区（未经 Director 复批）

- 重开 SHAKE VF / Â-GM 缓存 / pointwise  
- 改 MIX 类型、blockDim、拒采环内 Sync、SyncAll 前 return  
- 擅自扩 44/87 或 6 路 fan-out  
- 混表、改 KEEP 阈值、无指令 commit/push  

---

## 7. 上机经验（Executor）

1. 每改 dual 路径只编 **H1 dual**；复用 hosta / B00d，忌三档重编（bisheng ≈40–50 min/次）。
2. Â 毒值对拍：`scripts/verify_a_expand.py`；poison `0xA5` 防假绿。
3. 双 AIV 可见性：unpack 后 **整 workspace** flush；各 AIV **只 flush 本行切片**；汇合后 lead 读 peer。
4. 实测尾 2 word 不落 GM：drain store + 可选 `SignExpandAOnePoly` 边界修补（见 KB）。

证据：`docs/notes/evidence-950-cube-mc/c-s65-a-*.txt`  
KB：`docs/notes/rg-950-dsa65-cube-expanda-kb.md`

---

## 8. 用户动作

H1 已收口；**服务器可关**。  
生产默认已翻为 **设备 ExpandA**（全参 Cube Sign/Verify）；950/910 lean 重测已 DONE。下一动作等 Director：FEEDBACK / H2 / 扩参优化。
