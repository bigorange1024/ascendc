# Encrypt/Encaps · 单 AIV · 全向量 · 知识库

> **核心问题**：ML-KEM-1024 在 **单 AIV、单 launch、底层全向量** 下实现 Encrypt + Encaps，SIM 与 liboqs 交叉正确。  
> **切割**：与 `Encrypt-cann-ntt-kb`（MIX/Cube）正交；禁抄其核。  
> **战役**：`graph-tests/aiv-kem-vector-sim/` · 图谱 `docs/rg-encrypt-aiv-vector.yaml`（**2026-09-14 机制图重做**：路线·INTT 硬门·禁 Host 中转·Encrypt 主导 Encaps 成本）  
> **角色（2026-09-13）**：**★固定双版本之一 · AIV NTT 线**（并列 cann-ntt EN16/EP07）

## 0. 锁定

### 0.1 用户锁定（2026-09-12）

| ID | 事实 |
|----|------|
| L1 | 参数 = **ML-KEM-1024**（k=4,n=256,q=3329,du=11,dv=5,η=2） |
| L2 | **单 AIV = 一核**；一核可跑完整单用例 |
| L3 | **单用例单 launch**；禁 Host 拆 NTT/matvec/pack 多 launch |
| L4 | **禁 Cube / 禁 CrossCore / 禁 GATE 胖 MIX** |
| L5 | 底层能力（NTT/SHA3/内积/编解码/压缩）**至少用到 Vector** |
| L6 | 验收 = SIM cpu+`SIM_DIRECT=1`；对拍 liboqs |
| L7 | 主控设计+图谱/KB；**subagent 编码**；强制 cannbot-skills（尤其 sync_audit） |
| L8 | **全 AscendC**：Â SampleNTT、t̂ ByteDecode、CBD、FO、NTT/变换均须设备同 launch；Host 不得预喂密码学中间态 |

### 0.2 ★固定交付形态（2026-09-13）

| ID | 事实 |
|----|------|
| L9 | **Encrypt 交付** = `AE-E-encrypt`（Host launch=1；全 AscendC） |
| L10 | **Encaps 交付** = `AE-P-encaps`（Host launch=1；设备 FO+Encrypt） |
| L11 | I/O：Encrypt `ek\|m\|r`+LUT→`c`；Encaps `ek\|m`+LUT→`c\|K`（FIPS **`r`**，禁生产 `coins`） |
| L12 | 并列版本：**cann-ntt** = EN16 / EP07（见 `Encrypt-cann-ntt-kb.md`） |
| L13 | NPU×30（2026-09-14 Ops12）：**hang=0**；Σ Task Duration：**Encrypt=1198.180 µs**、**Encaps=1252.860 µs** |
| L14 | 相对 cann：Encrypt/Encaps ≈ **2.07–2.08×**；Decrypt 反而更快（320 vs 455）。Encaps≫KEM KeyGen，因纯向量路径上 Encrypt 族（含 INTT+compress）相对 KeyGen 更贵 |

## 1. 架构不变量

| ID | 不变量 |
|----|--------|
| A1 | `KERNEL_TYPE_AIV_ONLY`，blockDim=1（单用例） |
| A2 | NTT 积木基线 = AV01（Gather 蝶形）；INTT 须同族向量实现（源包无 INTT，本线新建） |
| A3 | 禁止整段纯标量扫 256 系数当主路径 |
| A4 | Encaps = FO 头（H/G）+ Encrypt；哈希优先设备向量 Keccak，允许分刀后置并入同 launch |
| A5 | 多核并行 = 多任务；用例间无 Sync（本战役先单用例） |
| A6 | **扩展语义（用户确认）**：单 AIV 可串行多用例；无需组件间同步；有多少 AIV 即可并行多少用例 |

## 1.1 相对 cann-ntt 的选型理由

| 维度 | 本线（AIV-only · 固定） | cann-ntt（MIX+Cube · 固定 EN16/EP07） |
|------|------------------------|--------------------------------------|
| 同步 | 核内闭环，无 AIC↔AIV | Prep→SyncAll→L2；CrossCore flag{1,2,3} |
| 并行 | 1 AIV↔1 任务自然映射 | 批摊销强，跨核编排重 |
| 输入契约 | 全设备：`ek\|m(\|r)` | 全设备：`ek\|m(\|r)`（1launch 已对齐） |
| SIM tick（Encrypt） | ≈1.89M | ≈0.99M（1launch） |
| NPU Σ Task Duration | Encrypt **1198.2** / Encaps **1252.9** µs（×30 hang=0） | Encrypt **577.3** / Encaps **605.5** µs（×30 hang=0） |

资产入口：[`graph-tests/aiv-kem-vector-sim/ASSETS.md`](../../graph-tests/aiv-kem-vector-sim/ASSETS.md)

## 2. 禁令（继承 + 本线）

| ID | 禁令 |
|----|------|
| B1 | 抄 `enc_cann_ntt` / examples encrypt 全核 |
| B2 | 引入 Cube / CrossCore flag 4/5/7/8 |
| B3 | 无 sync_audit 声称通过 |
| B4 | 假绿：golden 与实现同源且无权威交叉 |
| B5 | git checkout -b / commit / push 未经用户当次授权 |

## 3. 积木来源（只读契约 / 可迁向量实现）

| 能力 | 来源 | 本线动作 |
|------|------|----------|
| 正向 NTT | `graph-tests/aiv-kem-vector-sim/aiv_ntt/AV01-*` | 迁入并扩 polyvec |
| INTT | 无现成 AIV 包 | **新建**向量 INTT（互逆根） |
| Keccak/SHA3 | `library/shared/keccak_f1600_kernel` | 设备向量封装 |
| ByteDecode12 | `library/shared/f203_byte_codec` / RB-T05 | 向量路径 |
| Compress/Encode | F203 compress/byteencode 探针笔记 | 向量路径 |
| golden/oracle | `f203_kem_ref` + liboqs | Host 交叉 |

## 4. 台账（随刀追加）

| 日期 | 刀 | 结果 | 笔记 |
|------|-----|------|------|
| 2026-09-12 | W0 | 本文件+图谱+QUEUE 落盘 | 开线 |
| 2026-09-12 | AE-E2 | **PASS** cpu+SIM c≡liboqs max=0；tick≈1.19M | HOST_SAMPLE；INTT 新建；sync 红线 0 |
| 2026-09-12 | AE-P2强 | **PASS**（主控复验） | DEVICE_FO+DEVICE_CBD；c/K max=0；SIM tick≈1384945；Â/t̂仍HOST |
| 2026-09-12 | AE-P2 | **PASS 强** DEVICE_FO+设备 CBD；c/K≡liboqs；tick≈1.39M | Â/t̂ SampleNTT 仍 Host |
| 2026-09-12 | 再验 | AE-E SIM tick≈**1200017**；AE-P SIM tick≈**1384867**；双端 c/K max=0 | 无代码改动 |
| 2026-09-12 | L8加锁 | 用户：必须全部 AscendC；旧 HOST_SAMPLE 完成口径作废 | 下发 TASK-AE-FULL-ASCENDC |
| 2026-09-12 | AE-FULL | **PASS**（主控复验） | 全 AscendC；AE-E tick≈1885458；AE-P tick≈1977711；c/K max=0；Host 仅 ek\|m(\|r)+表 |
| 2026-09-13 | 双版本锁 | **★固定 AIV 线** = AE-E / AE-P | 与 cann-ntt EN16/EP07 并列 |
| 2026-09-14 | Ops12 NPU×30 | **PASS** hang=0；AE-E ΣTD=1198.180；AE-P ΣTD=1252.860 | 见 `qa/2026-09/2026-09-14-ops12-npu30-task-duration.md` |
