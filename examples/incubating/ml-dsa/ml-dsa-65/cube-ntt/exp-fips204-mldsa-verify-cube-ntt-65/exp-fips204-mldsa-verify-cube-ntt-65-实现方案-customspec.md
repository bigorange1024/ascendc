# exp-fips204-mldsa-verify-cube-ntt-65
# FIPS 204 Verify_internal · ML-DSA-65 · route=cube-ntt · 实现方案 customspec

**状态**：`#方案#` / customspec 草稿（2026-10-05）· **禁止本阶段写实现代码**  
**目标目录**：`examples/incubating/ml-dsa/ml-dsa-65/cube-ntt/exp-fips204-mldsa-verify-cube-ntt-65/`  
**CT**：`docs/specs/closure-tables/T-MLDSA-CUBE-65-INCUBATING.yaml`（`permit=GRANTED` · Write-prep）  
**能力**：`C-DSA65-VERIFY-CUBE`（Γ certified · 用户 2026-10-05）  
**探针基线（只读判决；禁编译期 #include）**：`ascendc-tests/probe-f204-cube-verify-device-65/`

## 0. 本阶段禁令

| 允许 | 禁止 |
|------|------|
| 本 customspec · INDEX 登记路径 | kernel / `main.cpp` / CMake / `run.sh` / `scripts/*.py` |
| 用户确认本规格并说「可以写代码」后交 pre-research | 未放行写码；晋级 `stable/`；分叉；自行 push |

## 1. 数学语义与 I/O

| 项 | 取值 |
|----|------|
| 标准 | FIPS 204 · Verify_internal · 参数集 **ML-DSA-65** |
| $(k,\ell)$ | (6,5) |
| $q,n,d$ | 8380417 / 256 / 13 |
| 路线专用 | γ₂ UseHint /32（ĉ=48）；44 禁套 /32；65/87 禁套 /88。 |
| **输入** | pk（1952 B）、M′、σ（3309 B） |
| **输出** | ok.bin（0=accept / 1=reject） |
| workspace | Host 预清；设备槽环回（承探针 userWs） |
| golden | ACVP internal · CPU+**SIM**（本轮**无 NPU 门禁**） |
| 旁证 tick | SIM accept **2897088** / reject **2530317** · tg10 tc139 / tg10 tc136 |

相位机（承探针 `ver_fused_1` · 4 墙）：
```
lead: VerPrep（Unpack · ‖z‖∞ · μ · SampleInBall · t1<<=D）→ ctrl
ALL:  早拒同退；CubeNTT(z/c/t1)；INTT(w)
lead: Host A_expand · UseHint → w1Encode → H≟c̃ → ok
```

## 2. AscendC 实现规划

### 2.1 AI Core 规模（强制）

| 项 | 计划 |
|----|------|
| 内核类型 | `KERNEL_TYPE_MIX_AIC_1_2` |
| launch | **恰好 1 次** fuse（`*_fused_1`） |
| `blockDim` | **16**（与探针 MIX 驻留一致；1 MIX≈1 用例） |
| AIC / AIV | 1 AIC + 2 AIV / MIX 语义；**禁**双 AIV 主人共享单 AIC 绑两例 |
| 数据划分 | 每 MIX 一份完整 Verify_internal；Cube tile=16 pad |
| 选型理由 | 对齐已绿探针；KEM 式驻留；用户钉死 1 MIX=1 用例 |

### 2.2 硬约束（工程）

- Cube 叶子：**KeyGen-like plain inline**（禁 `ASCENDC_NOINLINE` 墙 → SIM SyncAll 挂死）
- 相位墙：`SyncAll` + lead flush + 全 AIV `FlushAivEntireDataCache` / DCCI（按探针）
- ExpandA：Sign/Verify **Host** `A_expand.bin`（禁设备每轮 SHAKE ExpandA 拖死）
- 自包含：源码落本目录；唯一外部依赖 `library/shared/`；**禁**链 `ascendc-tests/` / aiv-ntt / 其它 examples
- 写码阶段从探针 **一次性 vendor** cube_ntt 后切断外链

### 2.3 MULTI_INST（incubating 预留）

| 变量 | 默认 | 含义 |
|------|------|------|
| `MULTI_INST` | 1 | 首版与探针一致；N>1 须另开验收（pk/sk/ok Local+DataCopy） |
| `RUN_ITERS` | 1 | 正确性=1；吞吐另议，禁 Host 串行×R 冒充 |

## 3. API 表（须写码前按查阅索引核对 PDF 页码）

> 下列为探针已用族；写码前在 `library/documents/CANN-AscendC算子开发接口参考-查阅索引.md` 复核，禁止凭记忆。

| 类别 | API / 机制 | 用途 |
|------|------------|------|
| 系统 | `GetBlockIdx` / `GetBlockNum` | MIX 角色 |
| 同步 | `SyncAll` / `PipeBarrier` | 相位墙 |
| 搬运 | `DataCopy` / `GlobalTensor` / `LocalTensor` / `TPipe` / `TBuf` | GM↔UB |
| 缓存 | `DataCacheCleanAndInvalid`（DCCI） | Scalar 写后跨核可见 |
| Cube | vendored `cube_ntt` NTT/INTT pipeline | pad16 tile |
| 哈希 | `library/shared/shake_xof_kernel` · keccak | Expand* / H |
| 禁 | aiv Gather NTT；`__gm__` 原地 RMW；零垫凑 $(k,\ell)$ | — |

## 4. 验收（incubating · 仅 CPU/SIM）

| 项 | 通过标准 |
|----|----------|
| CPU | ACVP 向量 PASS（Verify：accept **与** reject） |
| SIM | CAModel PASS；记 Total tick（旁证，非 NPU） |
| NPU | **本 CT 不做门禁**（stable 另议） |
| liboqs RT | 写码后尽量对齐 aiv incubating 脚本；不阻塞本 customspec 定稿 |

## 5. 参照（只读）

- 参数卡：`docs/specs/fips204-mldsa65-parameter-card.md`
- 战役：`docs/notes/F204-ML-DSA-cube-ntt-KEM式驻留与实验战役.md`
- 教训：KeyGen/Sign/Verify cube 笔记 · `docs/notes/F204-ML-DSA-cube-Verify-工程教训.md`
- aiv incubating 对形：`examples/incubating/ml-dsa/ml-dsa-65/aiv-ntt/exp-*-aiv-ntt-65/`（禁抄 aiv 引擎）

## 6. 写码放行条件

1. 用户确认本 customspec（可改后定稿）  
2. 用户明确「可以写代码」或 `【预研】`  
3. CT `T-MLDSA-CUBE-65-INCUBATING` 仍 `permit=GRANTED`  
4. Methodology Reviewer Write-prep PASS（customspec 齐后）

更新：2026-10-05
