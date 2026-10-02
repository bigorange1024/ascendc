# AscendC · MULTI_INST 标量 GM 写丢 32B — 知识库

**读者**：写/改 AscendC 多 AIV（`blockDim`/`MULTI_INST`≥2）算子、做 Host 回读对拍的实现者与 Agent  
**目的**：把「多实例下标量写 GM 丢整颗 32B」从个案坑提升为**可复用写出不变量 + 假绿门禁**  
**图谱**：[`docs/rg-ascendc-engineering.yaml`](../rg-ascendc-engineering.yaml)  
  · `F-SCALAR-GM-U8-DROP-32B` · `F-ONE-SURFACE-GREEN-NOT-CLASS` · `F-OK-ZERO-EXPECT-FALSE-GREEN`  
  · `J-SCALAR-GM-CLASS-HAZARD` · `J-MI1-CPU-NOT-SUFFICIENT-GM` · `D-HOST-GM-LOCAL-DATACOPY`  
**相关**：[`ascendc-engineering-kb.md`](ascendc-engineering-kb.md) §3 · [`ascendc-DataCopy与数据搬运知识库.md`](ascendc-DataCopy与数据搬运知识库.md) · [`F204-ML-DSA-KeyGen-PACK与HostKEYGEN-aiv-ntt.md`](F204-ML-DSA-KeyGen-PACK与HostKEYGEN-aiv-ntt.md)

---

## 0. 本文怎么读

| 章节 | 内容 | 是否依赖本仓库路径 |
|------|------|-------------------|
| §1 | 现象契约（32B 块丢失指纹） | 否 |
| §2 | 工程不变量 | 否 |
| §3 | AscendC 落地（Local + DataCopy / 槽宽） | 少量 |
| §4 | 验证门禁与假绿 | 否 |
| §5 | 可复用检查单 | 否 |
| §6 | 本仓案例时间线 | 是 |

---

## 1. 现象契约（诊断指纹）

在 **多 AIV 同 launch**（交付语 `MULTI_INST=N`，`blockDim=N`）下，若设备用 **`__gm__ uint8` 逐字节标量写** 把业务结果落到 Host 回读缓冲，可能出现：

| 指纹 | 含义 |
|------|------|
| `got` 与 `ref` **长度相等**，但 `max≠0` | 不是短写/截断，是内容错 |
| 坏字节 **聚成整颗 32B 对齐块**（常全 0） | 与 VU/MTE **block=32B** 粒度同阶 |
| **某一实例**错、邻实例对（常见 inst0 错 / inst1 对） | 多核写出竞态/可见性，非整核算法错 |
| **同一核另一输出面仍对** | 例如 sk 对而 pk 错，或反过来 |
| **CPU 孪生绿、SIM/NPU 红** | 孪生对标量 GM 写更宽容 |

**不是**「偶发单字节噪声」；优先怀疑 **写出通路**，不要先改采样/NTT 数学。

---

## 2. 工程不变量

1. **标量 `__gm__ uint8` 写 ≠ 可靠 Host 可见落盘**（在 MULTI_INST≥2 + SIM/NPU 上）。  
2. **「某一输出面碰巧绿」⇏「同类写出安全」**。修 pk 之后 sk 仍可爆；sk「一直绿」只是尚未压到。  
3. **期望值为 0 的对拍可掩盖写出失败**（Host `memset(ok,0)` + expect accept=0）。  
4. **`MULTI_INST=1` 绿或仅 CPU 绿** 关闭不了多 AIV GM 写出门禁。  
5. 可靠默认：**本地拼完整包 → UB→GM `DataCopy`，长度 ≡0 mod 32**。

与已有钉子对齐：`D-CORRECTNESS-WRITEOUT`（禁业务依赖 `SetValue`→GM）是同一家族；本条补的是 **`uint8` 标量下标写** 与 **MULTI_INST** 交叉面。

---

## 3. AscendC 落地模型

### 3.1 推荐写出

```text
栈/UB 侧拼 pkLocal / skLocal / okWords[8]
    → PipeBarrier
    → DataCopy(GM, UB, nWords)   // nWords*4 ≡ 0 (mod 32)
    → PipeBarrier
Host 再按契约裁成文件布局（例如 ok 每实例只落 4B）
```

本仓惯用原语名：`CopyWordsToGm`（挂在 NTT/引擎 `TPipe` 的 `dataBuf` 上）。**各参数组/各算子引擎应暴露同一能力**，禁止只在某一目录「私藏」。

### 3.2 小状态（4B `ok` 等）

`DataCopy` 最小有效粒度按 **32B block** 计。若每实例 `ok` 仅占 4B 且紧挨排布，32B 写出 **会踩踏邻实例**。

正确做法：

- 设备侧每实例 **`kOkStrideBytes=32`** 槽；  
- Host 回读后 **pack** 成契约 `4×N` 的 `ok.bin`。

### 3.3 禁止的半成品吸收

**禁止**「先标量写 GM 的 pk，再从 GM 读回做 `H(pk)`」。多 AIV 下读到的可能是半成品；应 **本地拼包吸收**，再一次性 DataCopy 落盘。

### 3.4 与 DataCopy KB 的关系

平台块粒度、对齐、CPU vs SIM 并行差异见 [`ascendc-DataCopy与数据搬运知识库.md`](ascendc-DataCopy与数据搬运知识库.md)。本文专责 **MULTI_INST × 标量 GM 字节写** 的正确性门禁。

---

## 4. 验证门禁与假绿

| 绿了什么 | 能证明 | 不能证明 |
|----------|--------|----------|
| CPU · MI=1/2 | 孪生路径自洽 | SIM/NPU 多 AIV 写出 |
| SIM · MI=1 | 单核写出大致可用 | 多 AIV 丢 32B |
| SIM/NPU · MI≥2 · **仅 accept（expect=0）** | 可能技术上「绿」 | ok 写出真发生（预置 0 假绿） |
| SIM/NPU · MI≥2 · **reject / 非零期望** + pk/sk/sig 全面对拍 | 多 AIV 写出面 | 加压不挂（另门） |

**硬要求（ML-DSA incubating↔liboqs 类 RT）**：

- `MULTI_INST≥2` 跑 SIM（有卡再 NPU）；  
- Verify 必须含 **reject**；  
- KeyGen 同时对拍 **pk 与 sk**（修一面后立刻看另一面）。

诊断口诀：`长度对 + 32B 块坏 + 单实例错 + 他面绿` → 先查标量 GM 写 / 槽宽 / 未对齐 DataCopy。

---

## 5. 可复用检查单（开路径 / Code Review）

写或改任何 Host 回读输出前：

1. 该缓冲是否仍有 **`__gm__ uint8` 下标赋值**？有 → 改 Local + DataCopy。  
2. DataCopy 长度是否 **≡0 mod 32**？小状态是否 **≥32B 槽**？  
3. 是否存在 **写 GM 再读回** 做哈希/吸收？有 → 改本地吸收。  
4. 门禁是否含 **MI≥2 × SIM/NPU**？是否含 **非零期望**？  
5. 修完一面后，是否 **对称回归** 其它输出面（pk↔sk、accept↔reject）？  
6. `CopyWordsToGm`（或等价）是否在 **本算子引擎** 可调用，而非只存在于兄弟参数组？

---

## 6. 附录：本仓案例时间线

### 6.1 2026-09-30 · KeyGen-87 · NPU MULTI_INST · **pk**

- 树：`examples/{stable,incubating}/…/mldsa-*-keygen-aiv-ntt-87/`  
- 现象：`sk` 常对、`pk` 错；失败核缺 **1×32B**（多为 ρ 全 0）。  
- 修法：`pkLocal` + `CopyWordsToGm`；mi=1/2/40 绿。  
- 台账：评审 `T-MLDSA-87-KEYGEN-Probe-STABLE-MULTI-INST-NPU-20260930.md`；注记 [`F204-ML-DSA-KeyGen-PACK与HostKEYGEN-aiv-ntt.md`](F204-ML-DSA-KeyGen-PACK与HostKEYGEN-aiv-ntt.md) §MULTI_INST。

### 6.2 2026-10-02 · incubating SIM MI=2 · **pk→44/65 漏移植；sk；ok**

| 步 | 现象 | 处理 |
|----|------|------|
| Phase A MI=1 | 44/65/87 liboqs RT 全绿 | — |
| Phase B MI=2 KeyGen-44 | pk 尾 32B 丢；sk 对 | 44/65 移植 `pkLocal`+`CopyWordsToGm` |
| Verify-44 reject | inst0 `ok=0`、inst1 `ok=1`；accept「绿」 | `WriteOk`→DataCopy；`kOkStrideBytes=32`；Host pack |
| KeyGen-87 | pk 已对；**sk 尾 32B 丢**（offset 4864） | `skLocal`+`CopyWordsToGm`（并回灌 44/65） |

证据目录（Cloud 工件，非 git）：`/opt/cursor/artifacts/mldsa_liboqs_rt_sim/`（`overnight_*`、`phase_b2_*`、`phase_87_mi2_*`）。

### 6.3 教训收束（给图谱的一句话）

**多 AIV 下标量写 GM 字节是系统性写出风险类；任何碰巧仍绿的输出面都只是尚未被压到。默认 Local 成包 + 32B 对齐 DataCopy；门禁用 MI≥2 + 非零期望防假绿。**
