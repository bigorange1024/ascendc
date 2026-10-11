# FIPS 205 / SHA2 算法调研与 AscendC 实现路径

**读者**：不熟悉 SHA2、要评估在 AscendC 上做 SLH-DSA-SHA2 的实现者  
**日期**：2026-10-10  
**范围**：SHA-256/SHA-512 算法结构 · 业界 SIMD/GPU · AscendC 单用例/Batch 方法 · 与 SLH-DSA-SHA2 的接口  
**不做**：本笔记不写代码、不开探针；结论供后续立项用。

---

## 0. 一句话结论

| 问题 | 答案 |
|------|------|
| SHA2 难不难？ | **中等**：比 Keccak 状态简单，但轮函数串行依赖强 |
| AscendC 能不能做？ | **能**；优先标量 OneShot（对齐现有 SHAKE 最优经验） |
| 单用例怎么做？ | **1 AIV 标量压缩函数**；可加 `PK.seed` 中间状态缓存 |
| Batch 怎么做？ | **多路独立哈希 lane 并行**（类 AVX2 multi-buffer），或 **多 AIV 各算一路**；勿指望「一条长消息内向量化轮函数」 |

---

## 1. SHA2 算法速览（给不熟的人）

规范：**FIPS 180-4**（Secure Hash Standard）。  
SLH-DSA-SHA2 主要用到：**SHA-256**、**SHA-512**（+ 基于它们的 **MGF1**）。

### 1.1 整体流水（Merkle–Damgård）

```text
消息 M
  → 填充（1 || 0* || 长度）
  → 切成定长块（SHA-256: 512 bit / 64 B；SHA-512: 1024 bit / 128 B）
  → 逐块：压缩函数 Compress(H_prev, block) → H_next
  → 最后一块的 H = 摘要（再截断到 n 字节给 SLH）
```

要点：**块与块之间串行**——下一块依赖上一块的链接值 \(H\)。  
因此「把同一条消息的多块用 SIMD 并着算」通常**行不通**（除非专门做消息调度的有限并行）。

### 1.2 SHA-256 vs SHA-512（对照表）

| 项 | SHA-256 | SHA-512 |
|----|---------|---------|
| 字长 | 32-bit | 64-bit |
| 块大小 | 64 B | 128 B |
| 轮数 | 64 | 80 |
| 状态 / 摘要 | 8×32 → 32 B | 8×64 → 64 B |
| 初始 IV | 固定 8 个常量 | 另一套固定常量 |
| 轮常量 \(K_t\) | 64 个 | 80 个 |

### 1.3 单块压缩函数在干什么

对每个消息块：

1. **消息调度（message schedule）**  
   - 前 16 个字 \(W_0..W_{15}\) = 本块大端字  
   - 其后用 \(\sigma_0,\sigma_1\)（旋转+异或+移位）展开到 \(W_{63}\)（256）或 \(W_{79}\)（512）

2. **64/80 轮主循环**  
   - 工作变量 \(a..h\) 拷自当前 \(H\)  
   - 每轮：  
     - \(\mathrm{Ch}(e,f,g)=(e\land f)\oplus(\neg e\land g)\)  
     - \(\mathrm{Maj}(a,b,c)=(a\land b)\oplus(a\land c)\oplus(b\land c)\)  
     - \(\Sigma_0(a),\Sigma_1(e)\)：若干旋转异或  
     - \(T_1=h+\Sigma_1(e)+\mathrm{Ch}+K_t+W_t\)  
     - \(T_2=\Sigma_0(a)+\mathrm{Maj}\)  
     - 然后 \(a..h\) 做一次「滑动」更新（强串行依赖）

3. **加回链接值**  
   - \(H_i \mathrel{+}= (a..h)\)（模 \(2^{32}\) 或 \(2^{64}\)）

**工程直觉**：热路径是「旋转 / 与 / 异或 / 模加」的紧循环；几乎没有矩阵乘或大向量规约可吃。

### 1.4 SLH-DSA-SHA2 还多了什么（相对「裸 SHA2」）

FIPS 205 §11.2：

| 参数 | 主要哈希 |
|------|----------|
| SHA2-128s/f（\(n=16\)） | 基本全用 **SHA-256** |
| SHA2-192/256 s/f（\(n=24/32\)） | **F、PRF → SHA-256**；**H、Tℓ、H_msg、PRF_msg → SHA-512** |

额外构造：

- **压缩 ADRS（22 字节）**，不是 SHAKE 那套 32B 原样吞  
- **PK.seed 零填充到一块**再吸：实现上几乎总是缓存「吸完第一块后的中间状态」  
  （SPHINCS+ / liboqs 的 `state_seeded`）  
- **MGF1-SHA-X** 用于 `H_msg`

这些是「算法胶水」，底层仍是 SHA-256/512 压缩函数。

---

## 2. 业界高效实现：两条正交轴

业界优化几乎总是先回答：

> 你是在加速 **一条消息**，还是加速 **很多条彼此独立的消息**？

### 2.1 单流（single-buffer / 单用例）

| 技术 | 代表 | 思路 |
|------|------|------|
| **SHA-NI**（Intel/AMD） | `SHA256RNDS2` / `SHA256MSG1/2` | 专用指令直接加速轮函数与消息调度；**单流延迟最优** |
| **ARM SHA2 扩展** | `SHA256H` / `SHA256H2` 等 | 同思路 |
| **手写标量 + 展开** | OpenSSL asm | 减少分支、寄存器调度、软件流水 |
| **同流多块调度并行**（有限） | Gueron et al. 2012 | 同一消息多块时，**消息调度**可部分并行；主轮仍受链接值约束 |

**SPHINCS+ 经验**（ePrint 2022/1726）：  
单缓冲调用走 **SHA-NI**，可并行的多缓冲走 **AVX2**——混合才是整签最优。

### 2.2 多流（multi-buffer / Batch）

| 技术 | 代表 | 思路 |
|------|------|------|
| **AVX2 multi-buffer** | Intel ISA-L / minio sha256-simd | 同时哈希 **4/8** 条独立消息；状态与 \(W_t\) 做成「lane 转置」布局 |
| **AVX-512 multi-buffer** | ISA-L | 同时 **16** 路；吞吐极高，适合服务器批量 |
| **GPU thread/block 批** | NVIDIA cuPQC-Hash | 每线程/每 warp/每 block 一条哈希或一棵 Merkle；靠 **海量独立作业** 吃满 SM |
| **Merkle 专用** | cuPQC Merkle API | 多树：一 block 一树（高吞吐）；单大树：多 block 子树再合并（低延迟） |

**关键约束（所有平台通用）**：

- Multi-buffer **要求消息彼此独立**（或同一层无数据依赖）。  
- 一条消息内部的链式压缩，SIMD **不能**把 64 轮变成「64 路并行」。  
- 短消息（SLH 里大量 ~1–2 个 SHA-256 块）更吃 **启动开销与状态缓存**，不吃「GB/s 长流吞吐」。

### 2.3 和 SLH-DSA 的贴合度

SLH-DSA 的哈希模式：

- **大量短、独立**的 F/PRF/H（WOTS 同一步、FORS 同层、树同层）→ 天然适合 **multi-buffer / 多核分片**  
- **串行链**（WOTS chain 深度方向）→ 必须 **单流**（SHA-NI 类或标量）  
- **PK.seed 第一块固定** → 缓存中间 IV，单流/多流都赚

业界 SPHINCS+ 优化正是：**串行用 SHA-NI，并行层用 AVX2 multi-buffer**。

---

## 3. AscendC 能力对照（我们有什么 / 没有什么）

| 维度 | 现状 | 对 SHA2 的含义 |
|------|------|----------------|
| 哈希专用指令 | **无**（无 SHA-NI 类） | 单流只能靠标量/通用 SIMD 拼 |
| 已有哈希栈 | Keccak/SHA3/SHAKE 标量 OneShot + UB 批 | **可抄工程模式**，不可抄置换核 |
| AIV SIMD | `Add`/`Shift*`/`And`?/`Or`/`Xor` 等矢量 API（须按需查索引） | 可做 **多路 lane** 的压缩，而非一轮内深度流水 |
| 多 AIV | `blockDim` + `GetBlockIdx` | Batch 可 **一核一路** 或 **一核多路** |
| Cube/AIC | 矩阵乘强 | **基本帮不上** SHA2 轮函数 |
| SIM 经验 | 标量 `uint32/64` 紧循环往往比重 UB 批更轻 | 单用例优先标量 OneShot |

---

## 4. AscendC：单用例实现方法

**目标**：一条短消息（SLH 典型 1–2 个 SHA-256 块，或少量 SHA-512 块）延迟最低。

### 方法 S1 — 标量 OneShot（**推荐默认 / 第一刀**）

```text
Sha256OneShot(out, in, inlen):
  H ← IV_256
  填充 → 分块
  for each block:
    W[0..15] ← BE32(block)
    expand W[16..63]
    (a..h) ← H
    for t in 0..63:  // 纯 uint32 旋转/与/异或/加
      ...
    H ← H + (a..h)
  写出摘要（再截断 n）
```

- 实现形态：对齐 `Shake256OneShotSafe` / `Sha3OneShot`  
  → `library/shared/sha2_kernel/sha2_oneshot.hpp`  
- 用核：**1 AIV**  
- 验收：vs `hashlib` / OpenSSL / liboqs  
- **为何先做这个**：无新硬件假设；正确性闭环最快；与 SHAKE 侧「SIM 最优=标量 OneShot」经验一致。

### 方法 S2 — 增量 API + `state_seeded`（**SLH 必做微优化**）

```text
seed_state(PK.seed):
  H0 ← Compress(IV, PK.seed || 0-pad to 64B)   // SHA-256
  缓存 H0（及 SHA-512 对应块）

F/PRF/H/...:
  从缓存 H0 继续吸 ADRS^c || 载荷 || padding
```

- 省掉 **每一次** 调用的第一块压缩（SLH 里次数极多）  
- SPHINCS+/liboqs 标配；AscendC 同样适用  
- 属于单用例路径上的 **算法级** 加速，不依赖向量化

### 方法 S3 — 单流 SIMD 软件流水（**后置，收益不确定**）

- 用矢量寄存器囤 \(W_t\)、或对 \(\sigma\) 展开做有限并行  
- 轮与轮之间仍有依赖 → AscendC 上很可能 **不如干净标量**  
- 仅当 S1 的 SIM/NPU 剖析显示热在调度而非依赖链时再试

### 单用例推荐

**S1 + S2**：标量 OneShot + PK.seed 状态缓存。  
不要一上来做单流向量化。

---

## 5. AscendC：Batch 实现方法

**目标**：\(N\) 条**彼此独立**的短 SHA2（例如同层 FORS 叶子、WOTS 同一步）。

### 方法 B1 — 单 AIV 上 N×OneShot 循环（**基线 / 往往已很快**）

```text
for i in 0..N-1:
  Sha256OneShot(out[i], msg[i], len[i])  // 可共用 state_seeded
```

- 与当前 SHAKE **Batch-SIM 最优**同构  
- 实现简单；先当正确性与性能基线  
- 统一 \(N=35\) 便于和 SHAKE 矩阵对照

### 方法 B2 — 单 AIV · Multi-buffer lane（**类 AVX2，主攻 Batch 吞吐**）

思路（ISA-L / sha256-simd）：

```text
同时维护 L 路独立状态 H[lane], W[t][lane]
for t in rounds:
  用矢量 Add/Xor/Shift 对 L 路同步做一轮
```

| 项 | 建议 |
|----|------|
| Lane 数 \(L\) | 先试 **4 或 8**（UB/寄存器压力与对齐） |
| 布局 | **结构 of 数组**：同一 \(W_t\) 的各 lane 连续，便于矢量 `Add` |
| 消息长度 | 各 lane **同长或按最长填充**（SLH 同层通常同形） |
| 依赖 | 仅跨 lane 无关；lane 内仍串行 64 轮 |

风险（对照 SHAKE 教训）：

- UB `GetValue`/`SetValue` 重路径可能在 SIM 上 **慢于** B1  
- 必须以 **同日公平对照**（B1 vs B2）决定是否默认，不能先验「向量一定快」

### 方法 B3 — 多 AIV · 一核一路（**真并行**）

```text
blockDim = min(N, 20)
core i: 处理 msg[i], msg[i+blockDim], ...
```

- 类似 SHAKE `Process()` 分片  
- **墙钟 / NPU ΣTD** 上最可能赢；SIM Total tick 可能近似核间累加，解读要小心  
- SLH 同层批（\(k\) 路 FORS、\(len\) 路 WOTS 同一步）天然适配

### 方法 B4 — 多 AIV × 每核 multi-buffer（**后期拼装**）

- 每核跑 B2 的 \(L\) 路，再乘 `blockDim`  
- 只在 B2、B3 各自证明有收益后组合

### Batch 推荐次序

1. **B1**（N×标量 + `state_seeded`）作默认与黄金基线  
2. 同层独立作业够多时试 **B3**（多 AIV）看 NPU  
3. 剖析后再试 **B2**（单核 multi-buffer）  
4. 禁止未对照就宣布「向量 Batch 最优」

---

## 6. 映射到 SLH-DSA-SHA2 工作分解

```text
库层
  sha2_256: OneShot + IncInit/IncBlocks/IncFinalize
  sha2_512: 同上
  mgf1_256 / mgf1_512
  seed_state(PK.seed) → state_seeded{256,512}

SLH 胶水
  ADRS → ADRS^c（22B）
  F / PRF / H / Tℓ / H_msg / PRF_msg（FIPS 205 §11.2）

探针
  probe-f205-sha2-toy          ：裸 SHA-256/512 CPU+SIM
  probe-f205-slhdsa-sha2-device ：与 shake-device 分家
```

建议里程碑：

| 步 | 交付 | 验收 |
|----|------|------|
| M0 | 本调研笔记 | （本文） |
| M1 | SHA-256 OneShot 标量 | CPU+SIM vs hashlib |
| M2 | `state_seeded` + 短 F/PRF 形参 | vs liboqs SHA2-128f |
| M3 | SHA-512 + MGF1 | 192/256 形参 |
| M4 | Batch=35 单核矩阵（对照 SHAKE） | tick 表 |
| M5 | 可选 B2/B3 | 仅当快过 B1 |

---

## 7. 风险与误区

1. **「有 SIMD 就能加速单条 SHA2」** — 轮间依赖强；无 SHA-NI 时单流向量化常亏。  
2. **「Batch = 把 ProcessInline 套上 SHA2」** — SHAKE 已证同核批 API 可能更慢；SHA2 也要公平对照。  
3. **忽略 `state_seeded`** — 丢掉 SLH-SHA2 最重要的常量化优化。  
4. **用 Cube 做哈希** — 不匹配。  
5. **s/f 六组以为哈希形状都不同** — Bridge 级微基准仍主要由 \(n\) 与 SHA-256/512 选型决定；树参数影响的是调用图而非压缩函数本身。

---

## 8. 参考（调研入口）

- FIPS 180-4 Secure Hash Standard  
- FIPS 205 §11.2 SLH-DSA Using SHA2  
- Gueron / Krasnov：并行消息调度加速哈希（ePrint 2012/067）  
- Intel ISA-L / multi-buffer SHA；minio `sha256-simd`（AVX2/AVX-512 转置多路）  
- SPHINCS+ with SHA-NI + AVX2（ePrint 2022/1726）  
- NVIDIA cuPQC-Hash（设备侧 SHA2 + Merkle 批模式）  
- 仓内对照：`library/shared/keccak_f1600_kernel/`、`qa/2026-10/2026-10-10-SLH-DSA-SHAKE六参数单核OneShot矩阵.md`

---

## 9. 给决策者的建议

| 若目标是… | 做法 |
|-----------|------|
| **尽快有正确的 SHA2 族** | M1→M2 标量 OneShot + `state_seeded` |
| **单用例性能** | 标量 + IV 缓存；别先向量化 |
| **Batch 性能** | 先 N×标量；再多 AIV；最后才 multi-buffer lane |
| **与 SHAKE 对齐评测** | 同样 6 参数 ×（batch=1 / 35）矩阵记 tick |

**总判**：AscendC 上实现 SHA2 **可行且路径清晰**；单用例走标量，Batch 走「独立多路」，业界 SIMD/GPU 的精华是 **multi-buffer 与树层并行**，不是单流轮函数魔法。
