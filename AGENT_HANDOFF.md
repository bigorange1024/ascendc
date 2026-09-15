# AGENT_HANDOFF

**日期**：2026-09-13  
**分支**：`cursor/kem-2launch-sticky-1534`

---

## ★ 定位

停既有 l18 debug → 新写 PKE/KEM；本侧验收/测试。  
**合 main**：收官 docs/qa（带 `__br-kem-2launch-sticky-1534`）；**scripts 不合 main**。

---

## ★ 目录规范（2026-09-13）

- **现行试验场**：仅 `graph-tests/`（连字符）。
- 旧根目录 `graph_tests/` **已删除**。hang toys、`enc_related/`、EN13、GT-20260903 探针文档已迁入 `graph-tests/frozen/frozen-*`（否决路线：禁使用/禁参考）。纪要在 `docs/research/…收官…`。

## ★ 固定双版本 Encrypt / Encaps（2026-09-13 锁）

两条产品线**并列固定**，互不抄核、互为对照：

| 版本线 | Encrypt | Encaps | 根目录 | Host launch | 形态 |
|--------|---------|--------|--------|-------------|------|
| **cann-ntt** | `EN16-encrypt-1launch` | `EP07-encaps-1launch` | `graph-tests/enc_cann_ntt/` | **1** | MIX/Cube；设备 Decode(+FO)→Prep→SyncAll→L2 |
| **AIV NTT** | `AE-E-encrypt` | `AE-P-encaps` | `graph-tests/aiv-kem-vector-sim/` | **1** | 单 AIV 全 AscendC；禁 Cube/CrossCore |

### 共同硬约束

- **全部密码学在 AscendC/NPU**；Host = I/O + ACL launch + 权威对拍。
- **I/O**：Encrypt `ek_pke|m|r`+LUT → `c`；Encaps `ek_kem|m`+LUT → `c|K`。禁 Host 写中间态当 case 输入。
- **命名**：FIPS 203 — 随机性为 **`r`**（禁生产路径写 `coins`）。
- 禁 GATE 4/8、SoftSync、flag 5/7；`SyncAll` 仅在 CrossCore Wait 环外。

### cann-ntt 证据（已锁）

| 项 | 结果 |
|----|------|
| SIM | EN16/EP07：`host_launch=1`，c(/K)≡liboqs max=0 |
| NPU×30 | `Encrypt_cann_ntt_1launch` / `Encaps_cann_ntt_1launch`：**pass=30 hang=0 fail=0**（910B3） |
| lean E2E | Encrypt **573.752 µs**；Encaps **606.332 µs**（Σ Task Duration） |
| 报告 | `/opt/cursor/artifacts/1launch_npu_report_20260914/` |

历史对照（**非**交付终点）：EN15/EP06 = Host launch=2。

### AIV NTT 证据（已锁）

| 项 | 结果 |
|----|------|
| SIM Encrypt/Encaps | AE-E / AE-P：c(/K)≡liboqs max=0；tick≈1.89M / 1.98M |
| SIM KeyGen/Decrypt/Decaps（2026-09-13 夜） | AK-G/AK-K/AD-D/AD-P 全 ≡liboqs max=0；tick≈1.28M / 1.36M / 0.46M / 2.51M |
| NPU | **未上**（另授权） |

入口：[`aiv-kem-vector-sim/INDEX.md`](graph-tests/aiv-kem-vector-sim/INDEX.md) · KB [`Encrypt-aiv-vector-kb.md`](docs/notes/Encrypt-aiv-vector-kb.md)

### 文档 / 图谱入口

| 资产 | 路径 |
|------|------|
| cann-ntt KB | [`docs/notes/Encrypt-cann-ntt-kb.md`](docs/notes/Encrypt-cann-ntt-kb.md) |
| AIV KB | [`docs/notes/Encrypt-aiv-vector-kb.md`](docs/notes/Encrypt-aiv-vector-kb.md) |
| 1-launch 战役 KB | [`graph-tests/enc_cann_ntt/encrypt-encaps-1launch-sim/KB.md`](graph-tests/enc_cann_ntt/encrypt-encaps-1launch-sim/KB.md) |
| cann-ntt DAG | [`docs/rg-encrypt-cann-ntt.yaml`](docs/rg-encrypt-cann-ntt.yaml) |
| AIV DAG | [`docs/rg-encrypt-aiv-vector.yaml`](docs/rg-encrypt-aiv-vector.yaml) |
| 试验场总览 | [`graph-tests/INDEX.md`](graph-tests/INDEX.md) |

---

## ★ 过夜战役 · KeyGen / Decrypt / Decaps 双路线 1-launch（2026-09-13）

战役书：[`CAMPAIGN-kg-dec-1launch-overnight.md`](graph-tests/history/campaigns/CAMPAIGN-kg-dec-1launch-overnight.md)  
证据板：`/opt/cursor/artifacts/kg-dec-1launch-overnight/BOARD.md`  
**本夜禁 NPU**（仅 cpu + `SIM_DIRECT=1`）。

| 算子 | cann-ntt | aiv-ntt |
|------|----------|---------|
| Alg.13 PKE KeyGen | `KG16` **PASS** tick=1026132 · IN `d[32]` | `AK-G` **PASS** tick=1276042 · IN `d[32]` |
| Alg.16 KeyGen_internal | `KK07` **PASS** tick=1207411 · IN `d‖z` | `AK-K` **PASS** tick=1358318 · IN `d‖z` |
| Alg.15 Decrypt | `DN16` **PASS** tick=624698 | `AD-D` **PASS** tick=456623 |
| Alg.18 Decaps_internal | `DP07` **PASS** tick=1746262 | `AD-P` **PASS** tick=2511344 |

硬门槛：Host launch=1；禁 SoftSync / Host mid-sync；FIPS I/O 命名；liboqs max=0。

### 可选下一刀（需授权）

1. ~~旧 `kg_related`/`dec_related` → `history/`~~ **第一批完成**；~~`enc_cann_ntt` 积木 / AV01~~ **第二批完成**；~~旧图谱/战役叙事~~ **第三批完成**；`toys` **刻意保留**（基本能力探针，不归档）。  
2. 双路线 NPU×30 / lean msprof（用户开服务器后再做）。  
3. Decaps 拒绝路径向量。  
4. 独立 brick msprof 细拆 NTT vs SHA3。

---

## ★ 旁路归档（勿当交付）

| 战役 | 状态 |
|------|------|
| [`encrypt-encaps-low-launch/`](graph-tests/history/encrypt-encaps-low-launch/INDEX.md) | **history**：AIV=1；cann-ntt **当时**交付门槛=2（已被 EN16/EP07 超越） |
| [`enc-encaps-cann-ntt-sim/`](graph-tests/history/enc-encaps-cann-ntt-sim/INDEX.md) | **history**：SIM 积木强完成（EN13–EP05） |
| [`aiv_ntt/AV01`](graph-tests/history/aiv_ntt/) | 单 AIV NTT 积木（**history**；表已 vendor 进六算子） |

---

## ★ 错峰

**Decrypt scalar 优化**（NPU，已归档）：[`decrypt-scalar-opt/`](graph-tests/history/decrypt-scalar-opt/INDEX.md) — 与 Encrypt 双版本错峰；非 DN16 正典。

---

## ★ 非 P0

- 再采核内指令 Timeline。  
- Tag5T vs cann-ntt 全链 KeyGen 换积木（另战役）。  
- 旧 l18 胖 MIX 对照消粘（只读，禁抄核）。

