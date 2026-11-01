# F204 · ML-DSA cube-ntt · NPU 真机矩阵计划（≥2026-10-08）

**日期**：2026-10-05（停机窗口起草 · **未上机**）  
**机时**：远程 NPU 国庆下电；本篇只定向量 / 探针 / 采集口径，**禁止**在停机期 SSH 空转。  
**对照笔记**：[`F204-ML-DSA-cube-vs-aiv-SIM-tick对照.md`](F204-ML-DSA-cube-vs-aiv-SIM-tick对照.md)

## 0. 硬约束

| 项 | 取值 |
|----|------|
| 驻留 | **1 MIX = 1 用例**（KEM 式；禁双主人共享 AIC） |
| 同向量 | cube 与 aiv **同一 ACVP tg/tc**（见下表） |
| 口径 | 记 `task_duration` / profiling Σus；**禁**把 SIM tick 外推 µs |
| 门禁 | `permit=DENIED` 仍禁 `examples/` Write；本矩阵只跑 `ascendc-tests/probe-*` |
| 收尾 | 测完 **禁** `agent_link_keepalive` |

## 1. 向量清单（与现绿探针一致）

### KeyGen（keyGen internalProjection · 各组首向量 / tc0）

| 参数组 | cube 探针 | aiv 对照探针 | ACVP |
|--------|-----------|--------------|------|
| 44 | `probe-f204-cube-keygen-device-44` | `probe-f204-aiv-ntt-keygen-device-44` | ML-DSA-44 · 首 tc |
| 65 | `probe-f204-cube-keygen-device-65` | `probe-f204-aiv-ntt-keygen-device-65` | ML-DSA-65 · 首 tc |
| 87 | `probe-f204-cube-keygen-device-87` | `probe-f204-aiv-ntt-keygen-device`（**无 -87 后缀 · 默认 87**） | ML-DSA-87 · 首 tc |

SIM 参考 tick（非 NPU）：44 **1929816** · 65 **3045077** · 87 **4796382**。

### Sign（sigGen · internal · deterministic）

| 参数组 | cube 探针 | aiv 对照 | ACVP |
|--------|-----------|----------|------|
| 44 | `probe-f204-cube-sign-device-44` | `probe-f204-aiv-ntt-sign-device-44` | tg**8** tc**106** |
| 65 | `probe-f204-cube-sign-device-65` | `probe-f204-aiv-ntt-sign-device-65` | tg**10** tc**136** |
| 87 | `probe-f204-cube-sign-device-87` | `probe-f204-aiv-ntt-sign-device`（默认 87） | tg**12** tc**166** |

SIM 参考 tick：44 **7468511** · 65 **4187034** · 87 **5013436**。

### Verify（sigVer · internal · accept + reject）

| 参数组 | cube 探针 | aiv 对照 | accept | reject |
|--------|-----------|----------|--------|--------|
| 44 | `probe-f204-cube-verify-device-44` | `probe-f204-aiv-ntt-verify-device-44` | tg8 tc**108** | tg8 tc**106** |
| 65 | `probe-f204-cube-verify-device-65` | `probe-f204-aiv-ntt-verify-device-65` | tg10 tc**139** | tg10 tc**136** |
| 87 | `probe-f204-cube-verify-device-87` | `probe-f204-aiv-ntt-verify-device`（默认 87） | tg12 tc**169** | tg12 tc**166** |

SIM 参考（accept/reject）：44 **2106910/2329598** · 65 **2897088/2530317** · 87 **3548417/3488891**。

## 2. 建议采集序（开机后）

```text
0. Cursor 侧 bundle sync（禁 CANNLab git pull）
1. 冒烟：任选 44-KeyGen cube -r npu 1 发（确认 ASCENDC_CASE_SUPPORTS_NPU 已开）
2. KeyGen 44→65→87：cube 与 aiv 各 1 发 · 同向量 · 记 task_duration
3. Sign 44→65→87：同上
4. Verify 44→65→87：accept+reject × cube+aiv
5. 写回 `qa/pqc_operators_perf_910B3.md` + 各 STATUS「NPU」行 + 对照笔记 NPU 节
6. 汇报「不用了」；禁 keepalive
```

干跑清单（本机无卡也可）：

```bash
bash scripts/cannlab/dsa_cube_npu_matrix_dryrun.sh
```

## 3. 上机前代码债（停机窗口已知）

| 债 | 现状 | 10/8 前处置 |
|----|------|-------------|
| cube 探针 `ASCENDC_CASE_SUPPORTS_NPU=0` | `run.sh` 显式禁 `-r npu` | 开 NPU 前改为 `1` + 去掉禁令（**勿在停机期盲开**） |
| `sync_then_run` `probe-cube` | 仍指向 **KEM** `probe-f203-cube-multi-inst-kem-keygen` | 另加 `dsa-cube-matrix` job 或改文档别名，避免误跑 |
| aiv-87 探针目录名 | **无** `-87` 后缀（`…-keygen/sign/verify-device`） | 矩阵脚本/笔记已按此对齐；勿臆造 `…-device-87` |
| Host `A_expand` / LUT | 已在 CPU/SIM 路径 | NPU 同路径；确认输入 bin 进板 |

## 4. 记录模板（每格一行）

| 算子 | 组 | 路线 | tg/tc | NPU task_duration | 正确性 | log |
|------|----|------|-------|-------------------|--------|-----|
| … | 44/65/87 | cube/aiv | … | µs | PASS/FAIL | `/opt/cursor/artifacts/…` |

## 5. 非目标

- 满核 multi-inst（本矩阵默认单核 1 MIX；满核另开命题）
- incubating/stable `examples/` Write
- 升 Γ（retrospective；另见 PENDING_CERT 话术）
