# FIPS 205 SLH-DSA-SHAKE-128{s,f} 参数卡（冷启动 · Host 实验）

**状态**：**实验草案**（2026-10-06）  
**现行 CT**：[`docs/specs/closure-tables/T-SLHDSA-SHAKE-128-HOST.yaml`](closure-tables/T-SLHDSA-SHAKE-128-HOST.yaml)  
**战役 RG**：[`docs/rg-slhdsa-shake128-host.yaml`](../rg-slhdsa-shake128-host.yaml)  
**缺项笔记**：[`docs/notes/F205-SLH-DSA-SHAKE-128-冷启动参数影响与缺项.md`](../notes/F205-SLH-DSA-SHAKE-128-冷启动参数影响与缺项.md)  
**禁令**：本刀 **仅 Host**；禁写 `examples/`；禁升 AscendC/incubating/stable；禁把 ML-DSA / ML-KEM 积木硬套成 SLH；禁 SHA2 参数组混入本 \(T\)。

---

## 0. 本卡服务的 \(T\)

| 项 | 值 |
|----|-----|
| 标准 | FIPS 205（SLH-DSA）· SHAKE 实例 |
| 参数组 | **仅** `SLH-DSA-SHAKE-128s` 与 `SLH-DSA-SHAKE-128f` |
| 现行范围 | **AscendC 实验算子**：KeyGen_internal（CPU）+ WOTS leaf0（CPU+SIM） |
| 路线 | ascendc-aiv-scalar（实验；非交付） |
| 不在范围 | SHA2-*；192/256；prehash；`examples/` 交付；Sign/Verify 全量 |

---

## 1. 真参数（FIPS 205 Table 1 · SHAKE）

| 符号 | 128s | 128f | 说明 |
|------|------|------|------|
| \(n\) | **16** | **16** | 安全参数 / 哈希输出字节 |
| \(h\) | **63** | **66** | 选 FORS 密钥的比特 |
| \(d\) | **7** | **22** | Hypertree 层数 |
| \(h'\) (hp) | **9** | **3** | XMSS 树高 |
| \(a\) | **12** | **6** | FORS \(t=2^a\) |
| \(k\) | **14** | **33** | FORS 树个数 |
| \(\lg w\) | **4** | **4** | WOTS+ 链索引比特（\(w=16\)） |
| \(m\) | **30** | **34** | 消息摘要字节 |

来源交叉：`thirdparty/liboqs/.../slh_shake.c` 中 `slh_dsa_shake_128s/f`。

### 尺寸（字节）

| 项 | 128s | 128f |
|----|------|------|
| pk | **32** | **32** |
| sk | **64** | **64** |
| σ | **7856** | **17088** |

---

## 2. 哈希实例（SHAKE）

FIPS 205 §10.1（SLH-DSA Using SHAKE）：

| 函数 | 实例 |
|------|------|
| \(H_{\mathrm{msg}}\) | SHAKE256(\(R\|\mathrm{PK.seed}\|\mathrm{PK.root}\|M\), \(8m\)) |
| \(F\) | SHAKE256(\(\mathrm{PK.seed}\|\mathrm{ADRS}\|M_1\), \(8n\)) |
| \(\mathrm{PRF}\) | SHAKE256(\(\mathrm{PK.seed}\|\mathrm{ADRS}\|\mathrm{SK.seed}\), \(8n\)) |
| \(\mathrm{PRF_{msg}}\) | SHAKE256(\(\mathrm{SK.prf}\|\mathrm{opt\_rand}\|M\), \(8n\)) |
| \(T_\ell\) / \(H\) | SHAKE256(\(\mathrm{PK.seed}\|\mathrm{ADRS}\|M_{*}\), \(8n\)) |

可挂靠底座：`C-SHAKE-XOF` · `C-KECCAK-F1600` · Host `thirdparty/tiny_sha3`（方法论复用，**非**算法等价于整套 SLH）。

---

## 3. Host I/O（本刀验收）

| 算子 | 输入 | 输出 | 验收 |
|------|------|------|------|
| KeyGen | 系统 RNG（liboqs） | pk/sk 尺寸匹配 | 成功且非全零 |
| Sign | sk + message | σ 尺寸匹配 | Verify accept |
| Verify | pk + message + σ | accept | 篡改 message → reject |

用例：`ascendc-tests/history/probe-f205-slhdsa-shake-host/`。

---

## 4. 修订

| 日期 | 变更 |
|------|------|
| 2026-10-06 | 冷启动首版；服务 `T-SLHDSA-SHAKE-128-HOST` Expand→Probe |
