# FIPS 204 ML-DSA-44 参数卡（实验开局 · 未锁生产）

**状态**：**实验草案**（2026-09-30）— formal-method Expand；**未**经用户锁生产  
**现行 CT**：[`docs/specs/closure-tables/T-MLDSA-44-KEYGEN.yaml`](closure-tables/T-MLDSA-44-KEYGEN.yaml)  
**工作模式**：[`docs/notes/F204-ML-DSA-多参数组-aiv-ntt-工作模式.md`](../notes/F204-ML-DSA-多参数组-aiv-ntt-工作模式.md)  
**标准**：FIPS 204 Table · 参数组 **ML-DSA-44**（历史 Dilithium2）  
**禁令**：禁零垫凑 \((k,\ell)\)；禁把 87 常量硬改冒充 44；禁把 ML-KEM \(q=3329\) 当本算术；KeyGen 阶段禁提前开 Sign 的 γ₁/γ₂ 实现

---

## 0. 本卡服务的 \(T\)

| 项 | 现行 |
|----|------|
| 参数组 | **仅 ML-DSA-44** |
| 算子 | **仅** KeyGen_internal（Alg.1 / 6） |
| 路线 | **aiv-ntt** |
| 不在范围 | Sign / Verify；ML-DSA-65；stable 晋级；NPU 性能最优 |

---

## 1. 公共参数（全 ML-DSA）

| 符号 | 值 | 备注 |
|------|-----|------|
| \(n\) | 256 | |
| \(q\) | **8380417** | ≠ ML-KEM 3329 |
| \(d\) | 13 | Power2Round |

---

## 2. ML-DSA-44 专用

| 符号 | 值 | 备注 |
|------|-----|------|
| \((k,\ell)\) | **(4, 4)** | 真参数；禁零垫 |
| \(\eta\) | **2** | 与 87 同；≠ 65 的 η=4 |
| \(\tau\) | 39 | KeyGen **不用** |
| \(\beta\) | 78 | KeyGen **不用** |
| \(\gamma_1\) | \(2^{17}\) | KeyGen **不用**（Sign 才用） |
| \(\gamma_2\) | \((q-1)/88=95232\) | KeyGen **不用** |
| \(\omega\) | 80 | KeyGen **不用** |
| \(\lambda\) / \(\tilde{c}\) | 128 / **32B** | KeyGen **不用** |
| 安全类别 | 2 | 以 FIPS 正文为准 |

### 2.1 打包尺寸（KeyGen 相关）

| 项 | 字节 | 推导 |
|----|------|------|
| `POLYETA_PACKEDBYTES` | 96 | η=2 |
| `POLYT1_PACKEDBYTES` | 320 | 10-bit |
| `POLYT0_PACKEDBYTES` | 416 | d=13 |
| **pk** | **1312** | \(32 + k\cdot 320\) |
| **sk** | **2560** | \(2\cdot32+64+\ell\cdot96+k\cdot96+k\cdot416\) |

（Sign 用 `POLYZ`/`W1`/`H` 尺寸本卡仅登记备忘，**不进** KeyGen Dep*。）

| 备忘（非本 T） | 值 |
|----------------|-----|
| `POLYZ_PACKEDBYTES` | 576（γ₁=2¹⁷） |
| `sig` | 2420 |

---

## 3. KeyGen 依赖直觉（须落图谱 id）

1. 本参数卡 · \(\mathbb{Z}_q\) · aiv-ntt/INTT（\(q,n\) 同 87）  
2. ExpandS **η=2** 在 \((k,\ell)=(4,4)\) 上重证（禁宣称 87 采样已覆盖）  
3. pk/sk pack 在 44 尺寸上重证  
4. KeyGen_internal 顶层 Host→Device  

可挂靠（≠ 44 KeyGen 已覆盖）：`C-DSA-MOD-Q`、`C-DSA-AIV-NTT`、`C-DSA-AIV-INTT`、`C-SHAKE-XOF`、eng-anti-hang / 假绿禁令。

---

## 4. I/O 草图

| 项 | 草案 |
|----|------|
| 输入 | ξ（32B） |
| 输出 | `pk`（1312B）、`sk`（2560B） |
| 对拍 | ACVP ML-DSA-44 KeyGen / liboqs |

`contract_declared`：本卡 + CT 声明上述草图 → true；**精接口仍须 customspec** 后方可 Write `examples/`。

---

## 5. 修订

| 日期 | 变更 |
|------|------|
| 2026-09-30 | Expand 初稿；服务 `T-MLDSA-44-KEYGEN` |
