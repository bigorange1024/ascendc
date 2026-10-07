#!/usr/bin/env python3
"""Append §「用这些 API 实现算法」to ML-DSA cube-ntt incubating customspecs."""
from __future__ import annotations

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]

# Shared cube-NTT recipe (identical engine across ops/params)
CUBE_ENGINE = r'''### 4.1 共用积木：一次 CubeNTT / CubeINTT 怎么拼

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
'''

KEYGEN_FLOW = r'''### 4.2 本算子相位：KeyGen_internal → API

```text
AIV0(lead): SHAKE Expand* / 采样 s1,s2,e → 系数域 poly 写 GM
            （shared keccak；非矢量 API；可选 GetValue/SetValue 填 LUT）
ALL:        SyncAll + DCCI
MIX:        CubeNTT(s1)     // §4.1；ℓ poly，pad16
AIV0:       Â∘ŝ1 + ê → t̂   // 点积：栈标量配对乘加（标量缺口）；Â 可设备 ExpandA 或预置
ALL:        SyncAll + DCCI
MIX:        CubeINTT(t)     // §4.1；k poly
AIV0:       Power2Round → t1,t0；pkEncode/skEncode
            落盘：LocalTensor 拼字节 → DataCopy → GM（禁 __gm__ 原地 RMW）
ALL:        SyncAll（收尾可见）
```

| FIPS 步骤 | 落在哪 | 主要 API |
|-----------|--------|----------|
| $H(\xi)\to\rho,\rho',\mathrm{K}$；ExpandS | AIV0 标量 | shared SHAKE |
| $\mathrm{NTT}(s_1)$ | MIX cube | §4.1 全套 |
| $\hat{t}\leftarrow\hat{A}\circ\hat{s}_1+\hat{e}$ | AIV0 | 标量乘加；`DataCopy` 进出 GM |
| $\mathrm{INTT}(\hat{t})$ | MIX cube | §4.1（inv LUT） |
| Power2Round / pk·sk pack | AIV0 | 标量 + `DataCopy` 写出 |

**写码要点**：Cube 叶子 plain inline（禁 `ASCENDC_NOINLINE` 墙）；1 launch fuse；业务 I/O 长度按本参数组 pk/sk 字节，不改 §3 dtype。
'''

SIGN_FLOW = r'''### 4.2 本算子相位：Sign_internal → API

```text
AIV0(lead): UnpackSk → s1,s2,t0；算 μ,ρ'（SHAKE）
ALL:        SyncAll + DCCI
MIX:        CubeNTT(s1‖s2‖t0)   // 44/87 可一批 pad16；65：须分墙，禁拼批 16+1
loop:       // 拒采环在设备内；每轮满 Cube 墙
  AIV0:     ExpandMask → y；读 Host A_expand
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
| ExpandA | Host `A_expand.bin` | 禁设备每轮 SHAKE ExpandA |

**写码要点**：拒采不得导致部分核跳过 `SyncAll`；65 sk 批必须分墙；Decompose γ₂ 与参数卡一致。
'''

VERIFY_FLOW = r'''### 4.2 本算子相位：Verify_internal → API

```text
AIV0(lead): VerPrep — UnpackPk/Sig；‖z‖∞；μ；SampleInBall；t1<<=D → 写 ctrl
ALL:        读 ctrl；早拒则 WriteOk(1) **同退**（禁部分核进墙）
ALL:        SyncAll + DCCI
MIX:        CubeNTT(z) · CubeNTT(c) · CubeNTT(t1)   // 可分墙；poly≤16 无需 Sign-65 式 16+1 拆
AIV0:       Â·ẑ − ĉ⊙t̂1（Host A_expand；标量 matvec）
ALL:        SyncAll + DCCI
MIX:        CubeINTT(w)
AIV0:       UseHint(γ₂) → w1Encode → H(μ‖w1)≟c̃ → ok.bin（0=accept / 1=reject）
            Local+DataCopy 写 ok；禁 __gm__ 原地 RMW
```

| FIPS 步骤 | 落在哪 | 主要 API |
|-----------|--------|----------|
| Unpack / ‖z‖∞ / SampleInBall / t1<<=D | AIV0 | 标量 + SHAKE；`DataCopy` |
| 早拒广播 | ALL | ctrl 字；全核同序 |
| NTT(z,c,t1) / INTT(w) | MIX cube | §4.1 |
| Â·ẑ − ĉ⊙t̂1 | AIV0 | 标量；Host `A_expand.bin` |
| UseHint / w1Encode / H≟c̃ | AIV0 | 标量；γ₂ **本参数组**（44=/88；65·87=/32） |

**写码要点**：4 墙相位；早拒与通过路径的 `SyncAll` 集合必须一致；accept **与** reject 双向量验收。
'''

CLOSING = r'''### 4.3 与 §3 的对应关系

- **计算热路径**只应出现 §3.1–3.2 已列 API；业务标量缺口（采样/舍入/打包）允许，但不得偷偷引入未列入的矢量/Cube API。
- 写码阶段：从探针 **一次性 vendor** `cube_ntt/` 后切断对 `ascendc-tests/` 的编译依赖；外壳相位按上表，勿改 I/O 契约。
'''


def section_for(path: Path) -> str:
    name = path.name
    if "keygen" in name:
        flow = KEYGEN_FLOW
    elif "sign" in name:
        flow = SIGN_FLOW
    elif "verify" in name:
        flow = VERIFY_FLOW
    else:
        raise SystemExit(f"unknown op: {path}")
    return (
        "## 4. 用这些 API 实现算法\n\n"
        "> 本节把 §1 相位机落到 §3 API 的调用顺序；写码时按此拼装，禁止另起一套未声明的 API 路径。\n\n"
        + CUBE_ENGINE
        + "\n"
        + flow
        + "\n"
        + CLOSING
        + "\n"
    )


def patch(path: Path) -> None:
    text = path.read_text(encoding="utf-8")
    if "## 4. 用这些 API 实现算法" in text:
        print(f"SKIP: {path}")
        return
    marker = "## 4. 验收"
    if marker not in text:
        raise SystemExit(f"missing {marker}: {path}")
    # renumber old 4/5/6 → 5/6/7
    text = text.replace("## 4. 验收", "## 5. 验收", 1)
    text = text.replace("## 5. 参照", "## 6. 参照", 1)
    text = text.replace("## 6. 写码放行条件", "## 7. 写码放行条件", 1)
    insert = section_for(path)
    text = text.replace("## 5. 验收", insert + "## 5. 验收", 1)
    # footer
    old = "更新：2026-10-05（API 全量表补全：计算类 I/O·参数·类型）"
    new = "更新：2026-10-05（API 全量表 + §4 算法拼装说明）"
    if old in text:
        text = text.replace(old, new, 1)
    elif "更新：2026-10-05" in text and "算法拼装" not in text:
        text = text.replace("更新：2026-10-05", new, 1)
    path.write_text(text, encoding="utf-8")
    print(f"OK: {path}")


def main() -> None:
    files = sorted(
        (ROOT / "examples/incubating/ml-dsa").glob(
            "**/cube-ntt/**/*-实现方案-customspec.md"
        )
    )
    if len(files) != 9:
        raise SystemExit(f"expected 9, got {len(files)}")
    for f in files:
        patch(f)


if __name__ == "__main__":
    main()
