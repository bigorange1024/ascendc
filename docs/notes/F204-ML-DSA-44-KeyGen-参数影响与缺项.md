# ML-DSA-44 KeyGen · 参数影响与缺项（Expand）

**CT**：`T-MLDSA-44-KEYGEN`  
**参照**：已交付 ML-DSA-87 KeyGen aiv-ntt（stable + shared `f204_*`）  
**规矩**：[`F204-ML-DSA-多参数组-aiv-ntt-工作模式.md`](F204-ML-DSA-多参数组-aiv-ntt-工作模式.md)  
**结论先行**：**禁止**把 87 KeyGen 源码改 `(k,ℓ)` 硬套；η=2 / `q,n,d` 可复用数学路径，但 **维数与字节布局须独立证据**。

---

## 1. 参数对照（KeyGen 切片）

| 符号 | 87 | 44 | KeyGen 是否消费 | 影响 |
|------|----|----|-----------------|------|
| \(q,n,d\) | 8380417 / 256 / 13 | **同** | 是 | NTT / Power2Round / mod_q **可挂靠** |
| \((k,\ell)\) | (8,7) | **(4,4)** | 是 | ExpandA 循环、s1/s2 长度、t 向量、workspace、pk/sk 长度 |
| \(\eta\) | 2 | **2** | 是 | ExpandS / η-pack **算法同构**；nonce 上界与矢量长仍随 \((k,\ell)\) |
| \(\gamma_1,\gamma_2,\tau,\omega,\tilde{c}\) | … | … | **否** | **本 T 不实现、不入库 Sign 专用积木** |

尺寸：pk 2592→**1312**；sk 4896→**2560**。

---

## 2. 能力分类（有界）

### 2.1 可复用（本 T 可写入 `reuse_from_gamma` / infer 挂靠）

| id | 理由 | 仍须注意 |
|----|------|----------|
| `C-DSA-MOD-Q` | 同 \(q\) | 不改接口 |
| `C-DSA-AIV-NTT` / `C-DSA-AIV-INTT` / `C-DSA-NTT` | 同 \((q,n)\) | 表与引擎可共享；禁改 87 探针目录凑 44 |
| `C-SHAKE-XOF` / `C-KECCAK-F1600` | 哈希原语 | 域分离串仍随算法步骤 |
| eng-anti-hang / `C-FAIL-FALSE-GREEN` / `C-BUILD-MODE` | 工程 | — |

### 2.2 须重证（同构 ≠ 已覆盖）

| 建议 id | 相对 87 | 为何不能直接用 `C-DSA-SAMPLE-KEYGEN` / `C-DSA-PACK-KEY` |
|---------|---------|--------------------------------------------------------|
| `C-DSA44-PARAM-CARD` | 新卡 | 87 卡只证 (8,7) |
| `C-DSA44-SAMPLE-KEYGEN` | η=2 同；\((k,\ell)\) 异 | 现共享库 `f204_sample_keygen` **写死** `kK=8,kL=7`；statement 钉 87 |
| `C-DSA44-PACK-KEY` | η-pack 同构；t0/t1 同比特宽；**布局长度异** | `f204_pack_key` 写死 87 尺寸 |
| `C-DSA44-KEYGEN` | 顶层 | Host/Device 整包 + ACVP-44 |

### 2.3 本 T 明确不做

- η=4（65）  
- γ₁=2¹⁷ pack / ExpandMask  
- γ₂=(q−1)/88 Decompose/UseHint  
- SampleInBall / Sign / Verify  

---

## 3. 禁硬套清单（编码红线）

| 禁止动作 | 原因 |
|----------|------|
| 在 `examples/.../ml-dsa-87/...` 内改 `kK/kL`「验证 44」 | 污染 87 证据；违反一参数组一树 |
| `#define` 覆盖 `f204_sample_keygen::kK` 后不改探针名/ACVP | 假绿；87 tests_ok 被静默破坏 |
| 复制 `dsa_gm_keygen.hpp` 只改三个常量不审计 UB/GM workspace | (4,4) 改变 scratch 与循环边界，须重算布局 |
| 把 Sign 的 γ 分支提前塞进 KeyGen CT | 扩大 \(T\)；违反一算子一刀 |

**允许的补缺形态**（Probe）：新建 `library/shared` 下 **44 命名空间/目录** 或显式参数化模块（保留 87 路径不变）；`ascendc-tests/probe-f204-*-44-*` 独立证据。

---

## 4. \(\mathrm{Dep}^*\) 草案 → Missing

```text
C-DSA44-KEYGEN
  ├─ C-DSA44-PARAM-CARD
  ├─ C-DSA-MOD-Q          （挂靠）
  ├─ C-DSA-NTT / C-DSA-AIV-NTT / C-DSA-AIV-INTT  （挂靠）
  ├─ C-DSA44-SAMPLE-KEYGEN
  ├─ C-DSA44-PACK-KEY
  ├─ C-SHAKE-XOF          （挂靠）
  └─ C-BUILD-MODE         （挂靠）
```

**MinimalFill 序（建议）**：

1. `C-DSA44-PARAM-CARD`（本卡 + CT/RG 齐）← **Expand 本刀**  
2. `C-DSA44-SAMPLE-KEYGEN`（Host ExpandS (4,4)·η=2）  
3. `C-DSA44-PACK-KEY`（Host pk/sk 1312/2560）  
4. `C-DSA44-KEYGEN` Host ACVP-44  
5. Device Gather KeyGen（另计 Probe；写设备前 cannbot sync-audit）  

`permit=DENIED` 直至用户命题 Write 且 \(M_{\mathrm{cert}}=\emptyset\)（retrospective 下先齐 `tests_ok`）。

---

## 5. 自动机立场（本阶段）

- 当前字前缀：`Init · Expand`  
- 本阶段完成条件：参数卡 + 本影响分析 + CT + 战役 RG + candidate 入库 + `rg_validate` 绿 + **Methodology Reviewer PASS**  
- 下一合法动作：`Probe` 队首 = `C-DSA44-SAMPLE-KEYGEN`（Expand PASS 后）

---

## 6. 修订

| 日期 | 变更 |
|------|------|
| 2026-09-30 | Expand 初稿 |
