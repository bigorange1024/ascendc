# stable-fips204-mldsa-sign-cube-ntt-87
# FIPS 204 Sign_internal · ML-DSA-87 · route=cube-ntt · 实现方案 customspec

**状态**：`#方案#` / customspec 草稿（2026-10-05）· **禁止本阶段写实现代码**  
**目标目录**：`examples/incubating/ml-dsa/ml-dsa-87/cube-ntt/stable-fips204-mldsa-sign-cube-ntt-87/`  
**CT**：`docs/specs/closure-tables/T-MLDSA-CUBE-87-INCUBATING.yaml`（`permit=GRANTED` · Write-prep）  
**能力**：`C-DSA87-SIGN-CUBE`（Γ certified · 用户 2026-10-05）  
**探针基线（只读判决；禁编译期 #include）**：`ascendc-tests/probe-f204-cube-sign-device-87/`

## 0. 本阶段禁令

| 允许 | 禁止 |
|------|------|
| 本 customspec · INDEX 登记路径 | kernel / `main.cpp` / CMake / `run.sh` / `scripts/*.py` |
| 用户确认本规格并说「可以写代码」后交 pre-research | 未放行写码；晋级 `stable/`；分叉；自行 push |

## 1. 数学语义与 I/O

| 项 | 取值 |
|----|------|
| 标准 | FIPS 204 · Sign_internal · 参数集 **ML-DSA-87** |
| $(k,\ell)$ | (8,7) |
| $q,n,d$ | 8380417 / 256 / 13 |
| 路线专用 | γ₁=2¹⁹ · γ₂=/32 · τ=60 · β=120；禁与其它参数组硬套。 |
| **输入** | sk（4896 B）、M′、rnd（det 可全 0） |
| **输出** | σ（4627 B） |
| workspace | Host 预清；设备槽环回（承探针 userWs） |
| golden | ACVP internal · CPU+**SIM**（本轮**无 NPU 门禁**） |
| 旁证 tick | SIM tick **5013436** · ACVP tg12 tc166 |

相位机（承探针 `sig_fused_1`）：
```
lead: UnpackSk → s1,s2,t0；μ,ρ'
ALL:  CubeNTT(s1‖s2‖t0)（65：sk 须分墙，禁拼批 16+1）
loop: ExpandMask → CubeNTT(y) → Â·ẑ → CubeINTT → Decompose → H→c̃ → …
      CubeNTT(c) → INTT 路径 → PackSig | 拒采（**每轮满 Cube 墙**；禁跳墙）
```

## 2. AscendC 实现规划

### 2.1 AI Core 规模（强制）

| 项 | 计划 |
|----|------|
| 内核类型 | `KERNEL_TYPE_MIX_AIC_1_2` |
| launch | **恰好 1 次** fuse（`*_fused_1`） |
| `blockDim` | **16**（与探针 MIX 驻留一致；1 MIX≈1 用例） |
| AIC / AIV | 1 AIC + 2 AIV / MIX 语义；**禁**双 AIV 主人共享单 AIC 绑两例 |
| 数据划分 | 每 MIX 一份完整 Sign_internal；Cube tile=16 pad |
| 选型理由 | 对齐已绿探针；KEM 式驻留；用户钉死 1 MIX=1 用例 |

### 2.2 硬约束（工程）

- Cube 叶子：**KeyGen-like plain inline**（禁 `ASCENDC_NOINLINE` 墙 → SIM SyncAll 挂死）
- 相位墙：`SyncAll` + lead flush + 全 AIV `FlushAivEntireDataCache` / DCCI（按探针）
- ExpandA：Sign/Verify **设备** `SignExpandA`/`VerExpandA`（禁 Host `A_expand.bin` 生产路径）
- 自包含：源码落本目录；唯一外部依赖 `library/shared/`；**禁**链 `ascendc-tests/` / aiv-ntt / 其它 examples
- 写码阶段从探针 **一次性 vendor** cube_ntt 后切断外链

### 2.3 MULTI_INST（incubating 预留）

| 变量 | 默认 | 含义 |
|------|------|------|
| `MULTI_INST` | 1 | 首版与探针一致；N>1 须另开验收（pk/sk/ok Local+DataCopy） |
| `RUN_ITERS` | 1 | 正确性=1；吞吐另议，禁 Host 串行×R 冒充 |

## 3. 全量 API 清单（查阅 CANN 9.0.0 · 探针实测）

> **强制**：每个拟用 API 一行；写码前在 `library/documents/CANN-AscendC算子开发接口参考-查阅索引.md` 复核 PDF 页码，禁止凭记忆改 dtype。  
> **探针同源**：`vendor/cube_ntt/{ntt.cpp,aic_func.hpp,aiv_func.hpp,cube_math.hpp}` 跨 44/65/87 · KeyGen/Sign/Verify **字节级同 API 集合**；参数组只改 poly 计数 / I/O 长度，**不改**下表 dtype 与调用形。  
> 在线 ID 前缀均为 `atlasascendc_api_`；A2 = Ascend910B / dav_c220。

### 3.1 计算类 — 矢量（PDF 2.3.3）

| API | 分类 | 在线 ID | A2 | 输入 dtype | 输出 dtype | 参数 / 调用形（本用例） | 备注 |
|-----|------|---------|----|------------|------------|-------------------------|------|
| `Add` | 2.3.3 | 07_0035 | √ | `LocalTensor<int32>` ×2 | `LocalTensor<int32>` | `Add(dst, src0, src1, count)`；`count`=tile/panel 元素数 | digit merge / Barrett schoolbook / bat reduce |
| `Adds` | 2.3.3 | 07_0054 | √ | `LocalTensor<int32>` + `int32` 标量 | `LocalTensor<int32>` | `Adds(dst, src, scalar, count)`；标量例：`+2*8380417`、`±q`、`+128`、`−8355712` | wrap_mod / digit split / signed reduce |
| `Sub` | 2.3.3 | 07_0036 | √ | `LocalTensor<int32>` ×2 | `LocalTensor<int32>` | `Sub(dst, src0, src1, count)` | digit extract / Barrett / merge |
| `Mul` | 2.3.3 | 07_0037 | √ | `LocalTensor<int32>` ×2 | `LocalTensor<int32>` | `Mul(dst, src0, src1, count)` | schoolbook digit 乘；wrap_mod mask |
| `Muls` | 2.3.3 | 07_0055 | √ | `LocalTensor<int32>` + `int32` 标量 | `LocalTensor<int32>` | `Muls(dst, src, scalar, count)`；标量例：`1`（拷贝）、`kDigitBase`、`mu`、`q`、`fold28`、`8191`、`8380417` | digit / Barrett / merge 主路径 |
| `ShiftLeft` | 2.3.3 | 07_0058 | √ | `LocalTensor<int32>` + `int32` shift | `LocalTensor<int32>` | `ShiftLeft(dst, src, shift, count)`；shift∈{7,8,10,12,15,21,23,28,…} | digit pack / Barrett / merge |
| `ShiftRight` | 2.3.3 | 07_0059 | √ | `LocalTensor<int32>` 或 `LocalTensor<uint32>`（`ReinterpretCast`） | 同输入 | `ShiftRight(dst, src, shift, count)`；有符号 / 无符号逻辑右移 | `ShiftRightU` 辅助；split_vec；Barrett；wrap_mod |
| `Cast` | 2.3.3 | 07_0073 | √ | `int32`→`half`→`int8`（**链式**） | `half` / `int8` | `Cast(dst, src, RoundMode::CAST_NONE, count)` | A2 **无**直连 int32→int8；见 `split_vec_int7x4/x2`、`split_vec_int8x3_balanced` |
| `SetDeqScale` | 2.3.3（Cast 伴） | 随 Cast | √ | 标量 `half` | — | `SetDeqScale((half)1.0f)`，Cast 链前调用 | digit split 必配 |
| `Max` | 2.3.3 | 算术族 | √ | `LocalTensor<int32>` ×2 | `LocalTensor<int32>` | `Max(dst, t1, t2, count)` | **仅** `wrap_mod_vec_runtime` |
| `Duplicate` | 2.3.3 | 既有索引 | √ | 标量 `int32` | `LocalTensor<int32>` | `Duplicate(dst, 0, count)` | 短 tile / panel 零垫（`validRows < tileRows`） |
| `Gather` | 2.3.3 | 07_0071 邻 | √ | `LocalTensor<int32>` src + `LocalTensor<uint32>` 字节偏移 LUT | `LocalTensor<int32>` | `Gather(dst, src, lut, 0U, count)`；LUT 存 `idx * sizeof(int32)` | **仅** four-step panel select/transpose；**禁** aiv 层间 Gather-NTT 引擎 |

### 3.2 计算类 — 矩阵 / Cube（PDF 2.3.2）

| API | 分类 | 在线 ID | A2 | 输入 dtype | 输出 dtype | 参数 / 调用形（本用例） | 备注 |
|-----|------|---------|----|------------|------------|-------------------------|------|
| `Mmad` | 2.3.2 | Cube/API07 | √ | `LocalTensor<int8>` A2、B2 | `LocalTensor<int32>` CO1 | `Mmad(c, a2, b2, MmadParams{m=ceil16(m), k, n, cmatrixInitVal})`；DSA：`AicMmad(subBench, n, n)`，`n=256` | 封装 `AicMmad::ComputeAccum` |
| `Fixpipe` | 2.3.2 | Cube/API07 | √ | `LocalTensor<int32>` CO1 | `GlobalTensor<int32>` GM | `Fixpipe(cGM, cLocal, FixpipeParamsV220{nSize,mSize,srcStride=ceil16(m),dstStride=n,ndNum=1,…})` | CO1→GM ND |
| `LoadData` | 2.3.2 | Cube/API07 | √ | `LocalTensor<int8>` A1 | `LocalTensor<int8>` A2 | `LoadData(a2[i*dstOff], a1[i*srcOff], LoadData2dParams{repeatTimes=ceil(k/32), srcStride=ceil(m/16), dstGap=0, ifTranspose=false})` | L1→L0A；cube block 16×32 |
| `LoadDataWithTranspose` | 2.3.2 | Cube/API07 | √ | `LocalTensor<int8>` B1 | `LocalTensor<int8>` B2 | `LoadDataWithTranspose(b2, b1, LoadData2dTransposeParams{repeatTimes=ceil(n/32), srcStride=ceil(k/32), dstGap=1, dstFracGap=0})` | L1→L0B + transpose |
| `DataCopy` + `Nd2NzParams` | 2.3.1→Cube 布局 | 07_0101 + Nd2Nz | √ | `GlobalTensor<int8>` GM | `LocalTensor<int8>` A1 | `DataCopy(a1Local, aGM, Nd2NzParams{ndNum=1, nValue=m, dValue=k, srcDValue=k, dstNzC0Stride=ceil16(m), …})` | GM ND→L1 NZ；**非**单独 `Nd2Nz()` 调用 |

### 3.3 搬运 / 资源（PDF 2.3.1 · 2.2 · 资源）

| API | 分类 | 在线 ID | A2 | 输入 dtype | 输出 dtype | 参数 / 调用形（本用例） | 备注 |
|-----|------|---------|----|------------|------------|-------------------------|------|
| `DataCopy`（count） | 2.3.1 | 07_0101 | √ | GM↔UB `int32`/`int8` | 同 | `DataCopy(dst, src, count)`；`count*sizeof(T)` 须 32B 对齐 | 主路径 GM↔UB |
| `DataCopy`（`DataCopyParams`） | 2.3.1 | 07_0101 | √ | 跨步 `int32`/`int8` | 同 | `{blockCount, blockLen(/32B), srcStride, dstStride}` | padded poly panel |
| `GlobalTensor` | 2.2 | 07_0007 | √ | — | GM 视图 | `SetGlobalBuffer((__gm__ T*)…, size)`；`T`∈{`int32`,`int8`,`uint8`} | 全部 GM I/O |
| `LocalTensor` | 2.2 | 07_0006 | √ | — | UB/L1/CO 视图 | `AllocTensor`/`Get`/`ReinterpretCast`；LUT 用 `GetValue`/`SetValue` | Get/Set 仅 LUT / 边角 |
| `TPipe` | 2.3 资源 | 07_0108 | √ | — | — | 每算子类单管道 | AIC + AIV |
| `InitBuffer` | 2.3 资源 | 07_0110 | √ | 字节数 | queue/buf | `pipe.InitBuffer(que, depth, bytes)` / `InitBuffer(buf, bytes)` | — |
| `TQue` | 2.3 资源 | 07_0137 邻 | √ | — | — | `TQue<TPosition::A1/A2/B1/B2/CO1/VECIN/VECOUT, depth>` + EnQue/DeQue/Alloc/Free | AIC=A*/CO1；AIV=VEC* |
| `TBuf` | 2.3 资源 | 07_0137 | √ | — | — | `TBuf<TPosition::VECCALC>` | 临时 / LUT / digits |
| `TPosition` | 2.2/资源 | — | √ | 枚举 | — | A1/A2/B1/B2/CO1/VECIN/VECOUT/VECCALC | — |

### 3.4 同步 / 缓存 / 系统

| API | 分类 | 在线 ID | A2 | 输入 / 输出 | 参数 / 调用形（本用例） | 备注 |
|-----|------|---------|----|-------------|-------------------------|------|
| `PipeBarrier` | 同步 | 常用 | √ | — | 主用 `<PIPE_ALL>`；AIV CrossCore Set 前可 `<PIPE_MTE3>` | 几乎每个计算/搬运块后 |
| `SyncAll` / `SyncAll<false>` | 同步 | 常用 | √ | — | 相位墙 `SyncAll()`；引擎内 `SyncAllCores`=`SyncAll<false>()` | **禁**在 CrossCore Wait 环内 |
| `CrossCoreWaitFlag` | 同步 | API07 | √ | — | `CrossCoreWaitFlag<2, PIPE_MTE2>(stateID)`；modeId=**2** | `__WAIT` |
| `CrossCoreSetFlag` | 同步 | API07 | √ | — | `CrossCoreSetFlag<2, PIPE_MTE2>(stateID)`；Set 前 PipeBarrier | `__SET`；flag 语义锁作者包 |
| `DataCacheCleanAndInvalid`（DCCI） | 2.3.8.2 | 索引 2026-10-03 | √ | `GlobalTensor<int32>` | `<int32, CacheLine::ENTIRE_DATA_CACHE, DcciDst::CACHELINE_OUT>(gm)` | Scalar 写 GM 后 / 跨核可见前；每 AIV |
| `GetBlockIdx` | 2.3 系统 | 07_0185 | √ | → `int` | AIC=`GetBlockIdx()`；AIV=`GetBlockIdx()/2` | MIX 角色 |
| `GetSubBlockIdx` | 2.3 系统 | 子块 | √ | → `int` | AIV 半核 id 0/1 | — |
| `GetSubBlockNum` | 2.3 系统 | 子块 | √ | → `int` | `==1` ⇒ AIC 角色 | — |
| `GetUserWorkspace` | 系统 | — | √ | `GM_ADDR` | `GetUserWorkspace(cube_workspace)` | cube scratch |
| `KERNEL_TYPE_MIX_AIC_1_2` | Utils | 编程指南 | √ | — | `KERNEL_TASK_TYPE_DEFAULT(KERNEL_TYPE_MIX_AIC_1_2)` | **非** `AIV_ONLY` |

### 3.5 设备哈希（非 CANN 矢量 API；工程共享库）

| 符号 | 契约 |
|------|------|
| SHAKE128/256 ProcessInline / OneShot | `library/shared/shake_xof_kernel/` + `keccak_f1600_kernel/`；域分离按 FIPS 204 ML-DSA；**勿**改 pk/sk/σ 布局偏移 |


### 3.6 数学步骤 → API 覆盖率

| 数学步骤 | 主路径 API | 覆盖 | 缺口 / 备注 |
|----------|------------|------|-------------|
| Cube NTT/INTT 矩阵蝶形 | `Nd2Nz`→`LoadData*`→`Mmad`→`Fixpipe` | 100% Cube | pad16 tile；`n=256` |
| digit split / merge / Barrett | `Cast`/`SetDeqScale`/`Add`/`Adds`/`Sub`/`Mul`/`Muls`/`Shift*`/`Max`/`Duplicate` | 100% 矢量 | 探针标量仅 CPU_DEBUG |
| four-step panel 选/转置 | `Gather` + `DataCopy` | 100% 矢量 | **非** aiv 层 NTT |
| AIC↔AIV 握手 | `CrossCoreSet/WaitFlag` + `PipeBarrier` | 100% | modeId=2 |
| 相位墙 / 跨核可见 | `SyncAll` + DCCI | 100% | lead flush 后全 AIV DCCI |
| Expand* / H / SHAKE | shared keccak | 标量 | 非矢量 API |
| Power2Round / Decompose / Pack / UseHint 等业务 | 栈标量 + Local+`DataCopy` | 标量缺口 | 与探针 STATUS 一致；写码阶段可局部向量化但不得改 I/O |
| 设备 ExpandA（Sign/Verify） | NPU 端到端 | — | 禁 Host `A_expand.bin` |

**主路径结论**：Cube NTT/INTT + digit/Barrett 为 **100% 计算 API 覆盖**；哈希与部分 FIPS 舍入/打包为 **显式标量缺口**（与探针一致）。

## 4. 用这些 API 实现算法

> 本节把 §1 相位机落到 §3 API 的调用顺序；写码时按此拼装，禁止另起一套未声明的 API 路径。

### 4.1 共用积木：一次 CubeNTT / CubeINTT 怎么拼

一次正向/逆向变换 = **AIV 数字拆分 → AIC 矩阵乘 → AIV 合并/Barrett**，由 CrossCore 串成三拍 FSM（flag ∈ {1,2,3} = SPLIT / MMAD / MERGE）。**AIC 与双 AIV 必须同进同出**；外层相位墙用 `SyncAll`（**禁** Wait 环内 `SyncAll`）。

```text
AIV: DataCopy(GM→UB int32)
  → Cast/SetDeqScale 链：int32 → half → int8（digit split；必要时 Duplicate 零垫）
  → DataCopy(+Nd2NzParams)：GM/UB ND → L1 NZ
  → CrossCoreSetFlag(SPLIT 完成)
AIC: CrossCoreWaitFlag → LoadData / LoadDataWithTranspose（L1→L0A/L0B）
  → Mmad(int8×int8→int32 CO1) → Fixpipe(CO1→GM int32)
  → CrossCoreSetFlag(MMAD 完成)
AIV: CrossCoreWaitFlag → Add/Sub/Mul/Muls/Shift*/Adds/Max 合并 digit + Barrett mod q
  →（four-step 段）Gather(panel select/transpose，字节偏移 LUT) + DataCopy
  → DataCopy(UB→GM)；PipeBarrier<PIPE_ALL> 穿插全程
```

| 子步骤 | API 组合 | 数据形态 |
|--------|----------|----------|
| 角色判定 | `GetSubBlockNum`/`GetSubBlockIdx`/`GetBlockIdx` | AIC vs AIV0/AIV1 |
| 缓冲 | `TPipe` + `TQue`(A1/A2/B1/B2/CO1/VEC*) + `TBuf` | 每算子类单管道 |
| 相位墙 | `SyncAll` + lead Scalar flush + 全 AIV DCCI | 跨核 GM 可见 |
| 工作区 | `GetUserWorkspace`；Host 预清；每墙新槽环回 | 禁设备清大块 |

方向：同一 FSM；Host 预置 **fwd** 或 **inv** LUT（`M4_ntt` / `M4_intt`）决定 NTT vs INTT。tile=`pad16`（不足 16 poly 零垫）；DSA `q=8380417` 走 **4-digit** 支路（非 Kyber 2-digit）。

### 4.2 本算子相位：Sign_internal → API

```text
AIV0(lead): UnpackSk → s1,s2,t0；算 μ,ρ'（SHAKE）
ALL:        SyncAll + DCCI
MIX:        CubeNTT(s1‖s2‖t0)   // 44/87 可一批 pad16；65：须分墙，禁拼批 16+1
loop:       // 拒采环在设备内；每轮满 Cube 墙
  AIV0:     ExpandMask → y；设备 ExpandA → Â
  ALL:      SyncAll + DCCI
  MIX:      CubeNTT(y)
  AIV0:     Â·ẑ 累加（标量）；Reduce32
  ALL:      SyncAll + DCCI
  MIX:      CubeINTT(acc)
  AIV0:     Decompose(γ₂)；H→c̃；SampleInBall c
  ALL:      SyncAll + DCCI
  MIX:      CubeNTT(c)
  AIV0:     ĉ⊙ŝ* 点积准备
  MIX:      CubeINTT(ĉ⊙ŝ1 / ĉ⊙ŝ2 / ĉ⊙t̂0) 分墙
  AIV0:     z / hint / 范数检验 → PackSig | 拒采（ctrl 字；全核同读后 continue/break）
```

| FIPS 步骤 | 落在哪 | 主要 API |
|-----------|--------|----------|
| UnpackSk / μ / ExpandMask / SampleInBall | AIV0 | SHAKE + 标量；`DataCopy` |
| 各次 NTT/INTT | MIX cube | §4.1 |
| Â·ẑ、ĉ⊙ŝ、Decompose、范数、PackSig | AIV0 | 标量算术；γ₂ **本参数组**（禁硬套） |
| ExpandA | 设备 SignExpandA/VerExpandA | 禁 Host `A_expand.bin` |

**写码要点**：拒采不得导致部分核跳过 `SyncAll`；65 sk 批必须分墙；Decompose γ₂ 与参数卡一致。

### 4.3 与 §3 的对应关系

- **计算热路径**只应出现 §3.1–3.2 已列 API；业务标量缺口（采样/舍入/打包）允许，但不得偷偷引入未列入的矢量/Cube API。
- 写码阶段：从探针 **一次性 vendor** `cube_ntt/` 后切断对 `ascendc-tests/` 的编译依赖；外壳相位按上表，勿改 I/O 契约。

## 5. 验收（incubating · 仅 CPU/SIM）

| 项 | 通过标准 |
|----|----------|
| CPU | ACVP 向量 PASS（Verify：accept **与** reject） |
| SIM | CAModel PASS；记 Total tick（旁证，非 NPU） |
| NPU | **本 CT 不做门禁**（stable 另议） |
| liboqs RT | 写码后尽量对齐 aiv incubating 脚本；不阻塞本 customspec 定稿 |

## 6. 参照（只读）

- 参数卡：`docs/specs/fips204-mldsa87-parameter-card.md`
- 战役：`docs/notes/F204-ML-DSA-cube-ntt-KEM式驻留与实验战役.md`
- 教训：KeyGen/Sign/Verify cube 笔记 · `docs/notes/F204-ML-DSA-cube-Verify-工程教训.md`
- aiv incubating 对形：`examples/incubating/ml-dsa/ml-dsa-87/aiv-ntt/exp-*-aiv-ntt-87/`（禁抄 aiv 引擎）

## 7. 写码放行条件

1. 用户确认本 customspec（可改后定稿）  
2. 用户明确「可以写代码」或 `【预研】`  
3. CT `T-MLDSA-CUBE-87-INCUBATING` 仍 `permit=GRANTED`  
4. Methodology Reviewer Write-prep PASS（customspec 齐后）

更新：2026-10-05（API 全量表 + §4 算法拼装说明）
