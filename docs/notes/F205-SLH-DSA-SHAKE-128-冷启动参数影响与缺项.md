# F205 SLH-DSA-SHAKE-128 冷启动：参数影响与缺项

**日期**：2026-10-06  
**命题**：用 formal-method + reasoning-graph-skill + cannbot-skills + 现有 SHA3/SHAKE，快速搭建 **Host** 级 FIPS 205 `SLH-DSA-SHAKE-128s/f` 实验路径，并记录墙钟与 token/配额。  
**现行 CT**：`T-SLHDSA-SHAKE-128-HOST`

---

## 1. 与已有 \(\Gamma\) 的关系（可复用 / 须重证 / 须新开）

| 资产 | 判定 | 说明 |
|------|------|------|
| `C-SHAKE-XOF` / `C-KECCAK-F1600` | **可复用（方法论）** | 证明仓内已有 SHAKE/Keccak 设备与 Host 路径；**不等于** SLH 域分离与 ADRS 已证 |
| `C-HOST-RNG` / `tiny_sha3` | **可复用（Host 哈希）** | Host 派生与 SHA3 实现可挂靠 |
| ML-DSA `C-DSA*` / ML-KEM Ops | **不可硬套** | 格密码 NTT/采样/打包与哈希树/WOTS+/FORS **算法不等价** |
| liboqs `SLH_DSA_PURE_SHAKE_128S/F` | **本刀 golden** | Host smoke 交叉源；非 AscendC 交付 |
| cannbot-skills | **本刀 Warn/跳过** | Host-only，无跨核握手；Device 刀再强制 sync-audit |

---

## 2. 128s vs 128f（同安全级 · 不同时延/尺寸）

| 维 | 128s（small） | 128f（fast） | 对实现影响 |
|----|---------------|--------------|------------|
| \(h,d,h'\) | 63 / 7 / 9 | 66 / 22 / 3 | Hypertree 形状不同；Sign 成本曲线不同 |
| \(a,k\) | 12 / 14 | 6 / 33 | FORS 树高 vs 树数权衡 |
| σ | 7856 B | 17088 B | 缓冲与吞吐 |
| \(n,\lg w\) | 同 16 / 4 | 同 | 哈希输出与 WOTS+ 宽度可共享代码路径 |

**结论**：参数卡与 Host 探针必须 **双组独立验收**；禁止只测 s 宣称 f 绿。

---

## 3. MinimalFill 建议序（本 \(T\) 裁剪）

| 序 | id | 为何 |
|----|-----|------|
| D0 | `C-SLHDSA-SHAKE128-PARAM-CARD` | Forbidden/真参数；禁零垫 |
| D1 | `C-SLHDSA-SHAKE128S-HOST` | 128s KeyGen/Sign/Verify Host smoke |
| D2 | `C-SLHDSA-SHAKE128F-HOST` | 128f 同上 |
| （后置 · 不进本刀） | ADRS / WOTS+ / FORS / HT / AscendC | 用户扩大命题再入库 |

---

## 4. Forbidden / 边界

- 禁止把 ML-DSA Host twin 改常量冒充 SLH。  
- 禁止 Host 冒充设备生产哈希主路径（本刀明确只做 Host）。  
- 禁止无 CT 写 `examples/`。  
- 禁止本刀升 \(\Gamma\)（`gamma_policy=retrospective`；实验成功再批量追溯）。

---

## 5. 实验计量（本笔记配套）

见 [`qa/2026-10/2026-10-06-SLH-DSA-SHAKE-128-冷启动实验日志.md`](../../qa/2026-10/2026-10-06-SLH-DSA-SHAKE-128-冷启动实验日志.md)。
