#!/usr/bin/env python3
"""Generate detailed stable Ops12 customspecs (history-PKE depth) for cube/aiv ×6."""
from __future__ import annotations

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
STABLE = ROOT / "examples/stable/ml-kem/ml-kem-1024"

# SIM ticks from qa/artifacts Part A; NPU µs from incubating×10 (同源参考)
META = {
    ("cube", "pke-keygen"): dict(
        alg="13", fips="K-PKE.KeyGen", title="PKE KeyGen",
        ops12="KG16", tick="1025785", npu="580.132",
        kernel="kg_fused_1", kernel_type="KERNEL_TYPE_MIX_AIC_1_2",
        io_in=r"\texttt{d.bin}（32\,B 确定性种子）+ 静态 NTT LUT",
        io_out=r"\texttt{ek\_pke.bin}（1568\,B）+ \texttt{dk\_pke.bin}（1536\,B）",
        pipeline=[
            r"$G(d)\to(\rho,\sigma)$（设备）",
            r"$\mathrm{SampleNTT}(\rho)\to\hat{A}$（$16\times$ poly）",
            r"$\mathrm{PRF}+\mathrm{CBD}_{\eta_2}\to\hat{s},\hat{e}$",
            r"Cube/向量 NTT 与矩阵乘：$\hat{t}\leftarrow\hat{A}\circ\hat{s}+\hat{e}$",
            r"ByteEncode$_{12}$ 写出 $\texttt{ek\_PKE}=\mathrm{ByteEncode}(\hat{t})\Vert\rho$、$\texttt{dk\_PKE}=\mathrm{ByteEncode}(\hat{s})$",
        ],
        files_cube="""  kg_fused_1.cpp
  kg_prep_phase.hpp / kg_compute_phase.hpp / kg_mmad_phase.hpp / kg_aiv_bodies.hpp
  aic_func.hpp / aiv_func.hpp / ntt_vec.hpp / basic.hpp / tiling.h / data_utils.h
  main.cpp / LAYOUT.md / STATUS.md / vendor/
  CMakeLists.txt / cmake/ / run.sh / scripts/""",
        files_aiv="""  aiv_pke_keygen.cpp
  generated/ / data_utils.h / main.cpp / STATUS.md
  CMakeLists.txt / cmake/ / run.sh / scripts/""",
    ),
    ("cube", "pke-encrypt"): dict(
        alg="14", fips="K-PKE.Encrypt", title="PKE Encrypt",
        ops12="EN16", tick="1004762", npu="574.352",
        kernel="enc_fused_1", kernel_type="KERNEL_TYPE_MIX_AIC_1_2",
        io_in=r"\texttt{ek\_pke}(1568\,B)+\texttt{m}(32\,B)+\texttt{r}/coins(32\,B)+静态 LUT",
        io_out=r"\textbf{仅} \texttt{c.bin}（1568\,B=$c_1\Vert c_2$）",
        pipeline=[
            r"设备 ByteDecode$_{12}$(\texttt{ek})$\to\hat{t}$；$\rho\leftarrow\texttt{ek}[1536:1568]$",
            r"$\mathrm{SampleNTT}(\rho)\to\hat{A}$；$\mathrm{PRF}+\mathrm{CBD}_{\eta_2}(r)\to y\Vert e_1\Vert e_2$",
            r"$\hat{y}\leftarrow\mathrm{NTT}(y)$；内积 $(\hat{u},\mathrm{tr})\leftarrow(\hat{A}^\top\mid\hat{t}^\top)\circ\hat{y}$",
            r"$u\leftarrow\mathrm{INTT}(\hat{u})+e_1$；$v\leftarrow\mathrm{INTT}(\mathrm{tr})+e_2+\mu(m)$",
            r"$c_1\leftarrow\mathrm{ByteEncode}_{11}(\mathrm{Compress}_{11}(u))$；$c_2\leftarrow\mathrm{ByteEncode}_{5}(\mathrm{Compress}_{5}(v))$",
        ],
        files_cube="""  enc_fused_1.cpp
  enc_prep_phase.hpp / enc_ek_decode_phase.hpp / enc_compute_phase.hpp
  enc_mmad_phase.hpp / enc_aiv_bodies.hpp
  aic_func.hpp / aiv_func.hpp / ntt_vec.hpp / basic.hpp / tiling.h / data_utils.h
  main.cpp / STATUS.md
  CMakeLists.txt / cmake/ / run.sh / scripts/""",
        files_aiv="""  aiv_encrypt.cpp
  generated/ / data_utils.h / main.cpp / STATUS.md
  CMakeLists.txt / cmake/ / run.sh / scripts/""",
    ),
    ("cube", "pke-decrypt"): dict(
        alg="15", fips="K-PKE.Decrypt", title="PKE Decrypt",
        ops12="DN16", tick="624690", npu="453.989",
        kernel="dn16_decrypt_fused_custom", kernel_type="KERNEL_TYPE_MIX_AIC_1_2",
        io_in=r"\texttt{dk\_pke}(1536\,B)+\texttt{c}(1568\,B)+静态 LUT",
        io_out=r"\textbf{仅} \texttt{m.bin}（32\,B）",
        pipeline=[
            r"ByteDecode$_{12}$(\texttt{dk})$\to\hat{s}$；拆 $c=c_1\Vert c_2$",
            r"Decompress+ByteDecode $\to u,v$",
            r"$w\leftarrow v-\mathrm{INTT}(\langle\hat{s},\mathrm{NTT}(u)\rangle)$",
            r"$m\leftarrow\mathrm{Compress}_{1}(w)$ 写出 32\,B",
        ],
        files_cube="""  dn16_decrypt_fused_custom.cpp
  prep_device_math.hpp / ntt_device_math.hpp / intt_device_math.hpp / light_cube.hpp
  tiling.h / data_utils.h / main.cpp / LAYOUT.md / STATUS.md
  CMakeLists.txt / cmake/ / run.sh / scripts/""",
        files_aiv="""  aiv_decrypt.cpp
  generated/ / data_utils.h / main.cpp / STATUS.md
  CMakeLists.txt / cmake/ / run.sh / scripts/""",
    ),
    ("cube", "kem-keygen"): dict(
        alg="16", fips=r"ML-KEM.KeyGen\_internal", title="KEM KeyGen",
        ops12="KK07", tick="1207416", npu="681.114",
        kernel="kk_fused_1", kernel_type="KERNEL_TYPE_MIX_AIC_1_2",
        io_in=r"\texttt{dz.bin}=$d\Vert z$（64\,B）+ 静态 LUT",
        io_out=r"\texttt{ek\_kem}+\texttt{dk\_kem}（含 $H(\texttt{ek})$、$z$ 尾）",
        pipeline=[
            r"内嵌 Alg.13 PKE KeyGen 得 \texttt{ek\_PKE}/\texttt{dk\_PKE}",
            r"设备 $H(\texttt{ek\_PKE})$；拼 \texttt{ek\_kem}/\texttt{dk\_kem}（FO 材料）",
            r"Host 仅 H2D $d\Vert z$+LUT，D2H 密钥对",
        ],
        files_cube="""  kk_fused_1.cpp
  kg_prep_phase.hpp / kg_compute_phase.hpp / kg_mmad_phase.hpp / kg_aiv_bodies.hpp
  kem_tail_device.hpp / aic_func.hpp / aiv_func.hpp / ntt_vec.hpp / basic.hpp
  tiling.h / data_utils.h / main.cpp / LAYOUT.md / STATUS.md / vendor/
  CMakeLists.txt / cmake/ / run.sh / scripts/""",
        files_aiv="""  aiv_kem_keygen.cpp
  generated/ / data_utils.h / main.cpp / STATUS.md
  CMakeLists.txt / cmake/ / run.sh / scripts/""",
    ),
    ("cube", "kem-encaps"): dict(
        alg="17", fips="ML-KEM.Encaps", title="KEM Encaps",
        ops12="EP07", tick="1070149", npu="604.092",
        kernel="enc_fused_1(+FO)", kernel_type="KERNEL_TYPE_MIX_AIC_1_2",
        io_in=r"\texttt{ek\_kem}+消息 $m$（32\,B）+ 静态 LUT",
        io_out=r"\texttt{c}(1568\,B)+\texttt{K}(32\,B)",
        pipeline=[
            r"FO 初始化：$(\bar{K},r)\leftarrow G(m\Vert H(\texttt{ek}))$ 等（设备）",
            r"内嵌 Alg.14 Encrypt（coins=$r$）得密文 $c$",
            r"写出共享密钥 $K$；禁 Host 代算 $c$/$K$",
        ],
        files_cube="""  enc_fused_1.cpp
  enc_fo_init_phase.hpp / enc_prep_phase.hpp / enc_compute_phase.hpp
  enc_mmad_phase.hpp / enc_aiv_bodies.hpp
  aic_func.hpp / aiv_func.hpp / ntt_vec.hpp / basic.hpp / tiling.h / data_utils.h
  main.cpp / STATUS.md
  CMakeLists.txt / cmake/ / run.sh / scripts/""",
        files_aiv="""  aiv_encaps.cpp
  generated/ / data_utils.h / main.cpp / STATUS.md
  CMakeLists.txt / cmake/ / run.sh / scripts/""",
    ),
    ("cube", "kem-decaps"): dict(
        alg="18", fips="ML-KEM.Decaps", title="KEM Decaps",
        ops12="DP07", tick="1746413", npu="1098.462",
        kernel="dp07_decaps_fused_1", kernel_type="KERNEL_TYPE_MIX_AIC_1_2",
        io_in=r"\texttt{dk\_kem}+\texttt{c}+静态 LUT",
        io_out=r"\texttt{K}(32\,B)（accept/reject 由 FO 选择）",
        pipeline=[
            r"拆 \texttt{dk}；Alg.15 Decrypt $\to m'$",
            r"重加密对照 + FO 常数时间选择 $K$/$\bar{K}$",
            r"单 Host launch 全链；中间态不落盘",
        ],
        files_cube="""  dp07_decaps_fused_1.cpp
  decaps_g_decode_phase.hpp / decaps_fo_tail_phase.hpp / dec_phase.hpp / dec_inc/
  enc_prep_phase.hpp / enc_compute_phase.hpp / enc_mmad_phase.hpp / enc_aiv_bodies.hpp
  aic_func.hpp / aiv_func.hpp / ntt_vec.hpp / basic.hpp / tiling.h / data_utils.h
  main.cpp / LAYOUT.md / STATUS.md
  CMakeLists.txt / cmake/ / run.sh / scripts/""",
        files_aiv="""  aiv_decaps.cpp
  generated/ / data_utils.h / main.cpp / STATUS.md
  CMakeLists.txt / cmake/ / run.sh / scripts/""",
    ),
}

# aiv shares math; override ticks/npu/kernel_type
AIV_OVR = {
    "pke-keygen": ("1275936", "781.775", "KERNEL_TYPE_AIV_ONLY", "AK-G"),
    "pke-encrypt": ("1885255", "1198.524", "KERNEL_TYPE_AIV_ONLY", "AE-E"),
    "pke-decrypt": ("456824", "320.466", "KERNEL_TYPE_AIV_ONLY", "AD-D"),
    "kem-keygen": ("1358182", "838.737", "KERNEL_TYPE_AIV_ONLY", "AK-K"),
    "kem-encaps": ("1977641", "1253.065", "KERNEL_TYPE_AIV_ONLY", "AE-P"),
    "kem-decaps": ("2511451", "1628.072", "KERNEL_TYPE_AIV_ONLY", "AD-P"),
}

PREAMBLE = r"""\documentclass[UTF8,a4paper,11pt]{ctexart}
\usepackage{amsmath,amssymb,booktabs,geometry,hyperref,longtable,array,seqsplit}
\geometry{margin=2.2cm}
\newcolumntype{L}[1]{>{\raggedright\arraybackslash}p{#1}}
\newcommand{\apiname}[1]{\texttt{\seqsplit{#1}}}
\newcommand{\dirname}[1]{\texttt{\seqsplit{#1}}}
\hypersetup{colorlinks=true,linkcolor=blue,urlcolor=blue}
"""


def tex_tt(s: str) -> str:
    """Escape underscores/hashes for use inside \\texttt{...}."""
    return s.replace("\\", "\\textbackslash{}").replace("_", "\\_").replace("#", "\\#")


def render(route: str, op: str) -> str:
    m = dict(META[("cube", op)])
    if route == "aiv":
        tick, npu, ktype, ops12 = AIV_OVR[op]
        m.update(tick=tick, npu=npu, kernel_type=ktype, ops12=ops12)
    name = f"stable-fips203-mlkem-{op}-{route}-ntt-k4"
    rel = f"examples/stable/ml-kem/ml-kem-1024/{route}-ntt/{name}/"
    route_cn = "MIX Cube / CrossCore（cube-ntt）" if route == "cube" else "纯 AIV / 禁 Cube·CrossCore（aiv-ntt）"
    files = m["files_cube"] if route == "cube" else m["files_aiv"]
    pipe = "\n  ".join(rf"\item {x}" for x in m["pipeline"])
    registry = {
        "pke-keygen": "pke-keygen",
        "pke-encrypt": "pke-encrypt",
        "pke-decrypt": "pke-decrypt",
        "kem-keygen": "kem-keygen",
        "kem-encaps": "kem-encaps",
        "kem-decaps": "kem-decaps",
    }[op]
    kernel_tt = tex_tt(m["kernel"])
    ktype_tt = tex_tt(m["kernel_type"])
    ops12_tt = tex_tt(m["ops12"])

    cube_api_extra = r"""
\apiname{Nd2Nz}/\apiname{LoadData}/\apiname{Mmad}/\apiname{Fixpipe} & Cube & API07 & $\checkmark$ & int8$\to$int32 & 封装 \texttt{AicMmad}；NTT/INTT 矩阵化 \\
\apiname{CrossCoreSetFlag}/\apiname{CrossCoreWaitFlag} & 同步 & API07 & $\checkmark$ & — & modeId=0x2；flag$\in\{1,2,3\}$ \\
""" if route == "cube" else r"""
\apiname{GatherMask}/\apiname{Gather} & 矢量 & API07 & $\checkmark$ & int16/32 & aiv-ntt 蝶形；cube 路线 NTT 段禁用 \\
"""

    cov_rows = "\n".join(
        rf"步骤 {i+1}（流水线） & 设备 AscendC & 100\%（相对 Ops12 FIXED） \\"
        for i, _ in enumerate(m["pipeline"])
    )

    aicore = (
        r"""核类型 & \texttt{KERNEL\_TYPE\_MIX\_AIC\_1\_2} \\
计划核数 & \texttt{aicore=1}（串行占用 1 颗 AI Core）；Host \textbf{launch=1} \\
AIC:AIV & 1 AIC + 2 AIV（同核 MIX） \\
数据划分 & 单 launch 全链；$k=4$ poly 在 AIV 间按阶段分片（见 LAYOUT） \\
选型理由 & 对齐 Ops12 FIXED 1-launch 已验收形态；减少 Host 粘性挂风险 \\"""
        if route == "cube"
        else r"""核类型 & \texttt{KERNEL\_TYPE\_AIV\_ONLY} \\
计划核数 & \texttt{aiv=1}；Host \textbf{launch=1} \\
AIC:AIV & 无 Cube；单 Vector 核跑全链 \\
数据划分 & 单 AIV 顺序完成 SampleNTT/CBD/NTT/INTT/打包 \\
选型理由 & 对齐 Ops12 aiv-kem-vector-sim 1-launch；与 cube 路线对照 \\"""
    )

    return f"""% {name} — ML-KEM-1024 {m['title']} · {route}-ntt 交付规格（详版）
% 编译：bash scripts/xelatex-clean.sh {rel}{name}-实现方案-customspec.tex
% 体例对齐：examples/history/history-stable-fips203-mlkem-pke-keygen-k4 与 frozen Encrypt customspec
{PREAMBLE}\\title{{{name}\\\\ML-KEM-1024 {m['title']} · {route}-ntt 交付规格}}
\\author{{ascendc 工程（stable 交付）}}
\\date{{2026-09-17}}
\\begin{{document}}
\\maketitle
\\begin{{abstract}}
本文档描述 \\textbf{{定型交付算子}} \\dirname{{{rel}}}：
在 \\textbf{{Atlas A2 / Ascend910B4（SIM）}} 与 \\textbf{{Ascend910B3（NPU 参考）}} 上以 AscendC 实现
FIPS~203 \\textbf{{Algorithm {m['alg']}}}（{m['fips']}；参数组 \\textbf{{ML-KEM-1024}}，$k=4$）。

\\textbf{{路线}}：{route_cn}。同源实现来自 incubating Ops12 晋级；对照 FIXED \\texttt{{{ops12_tt}}}。

\\textbf{{生产 I/O}}：
\\begin{{itemize}}
  \\item \\textbf{{输入}}：{m['io_in']}。
  \\item \\textbf{{输出}}：{m['io_out']}。
  \\item \\textbf{{禁止}}将 $\\hat{{A}}$、$\\hat{{s}}$、$u$、$v$、中间 FO 态等以 \\texttt{{.bin}} 落盘到 \\texttt{{input/}}/\\texttt{{output/}}，或经 Host 代算冒充设备输出。
\\end{{itemize}}

\\textbf{{自包含原则}}：AscendC / Host 脚本 \\textbf{{全部 vendored 于本目录}}。
\\textbf{{唯一允许的外部代码依赖}}：仓库 \\dirname{{library/shared/}}（SHAKE/Keccak 等）+ 仓库 \\texttt{{scripts/}} CANN 运行壳。
\\textbf{{禁止}}编译期/运行时 \\texttt{{\\#include}}/import：\\dirname{{incubating/}}、\\dirname{{graph-tests/}}、\\dirname{{ascendc-tests/}}、\\dirname{{thirdparty/}}、其它 \\texttt{{exp-*}}/\\texttt{{stable-*}}。

\\textbf{{设备 Launch}}：Host \\textbf{{1}} 次（单融合核）。中间 GM \\textbf{{仅设备内 handoff}}，不落盘。
SIM Total tick（2026-09-17 Part~A）$\\approx$ \\textbf{{{m['tick']}}}；
NPU $\\Sigma$ Task Duration 参考（incubating 同源 $\\times$10，2026-09-17）$\\approx$ \\textbf{{{m['npu']}}}~$\\mu$s。

baseline-registry：\\dirname{{docs/specs/fips203-mlkem1024-{registry}-baseline-registry.md}}。
\\end{{abstract}}

\\tableofcontents
\\newpage

\\section{{工程约束（自包含）}}

\\subsection{{允许的外部依赖}}

\\begin{{longtable}}{{@{{}}L{{4.5cm}}L{{8.5cm}}@{{}}}}
\\toprule
路径 & 用途 \\\\
\\midrule
\\dirname{{library/shared/shake\\_xof\\_kernel/}} & AscendC SHAKE XOF（SampleNTT / PRF / FO） \\\\
\\dirname{{library/shared/keccak\\_f1600\\_kernel/}} & Keccak-f[1600]（若派生需要） \\\\
\\dirname{{library/shared/}} & 公共头（\\texttt{{shake\\_general.h}}、byte codec 等） \\\\
仓库 \\texttt{{scripts/}} & \\texttt{{env.sh}} / \\texttt{{sim\\_env.sh}} / \\texttt{{runtime\\_env.sh}}（非业务源码） \\\\
CANN / tikicpulib & 工具链与 CAModel 仿真 \\\\
\\bottomrule
\\end{{longtable}}

\\subsection{{禁止的外部依赖与不安全 I/O}}

\\begin{{itemize}}
  \\item \\textbf{{incubating / graph-tests / ascendc-tests / thirdparty}} 的编译期 include 或 Python import（允许历史一次性 vendor 抄入后切断外链）。
  \\item liboqs 作为 \\textbf{{生产运行时依赖}}（仅作 golden/KAT/roundtrip \\textbf{{外层}}对照）。
  \\item 将算法中间态写成 \\texttt{{input/*.bin}} / \\texttt{{output/*.bin}} 作为交付契约。
  \\item Host 对拍以外的密码学计算写回 \\texttt{{output/}} 冒充设备结果。
  \\item prep$\\leftrightarrow$compute 之间 \\textbf{{D2H 再 H2D}} 中转中间态（本交付为单 launch，无跨 launch 文件交接）。
\\end{{itemize}}

\\subsection{{唯一交付路径}}

\\begin{{longtable}}{{@{{}}L{{4.2cm}}L{{8.8cm}}@{{}}}}
\\toprule
组件 & 锁定配置 \\\\
\\midrule
核入口 & \\texttt{{{kernel_tt}}}（或同构单文件核）；\\texttt{{{ktype_tt}}} \\\\
Host launch & \\textbf{{1}}；\\texttt{{ASCENDC\\_CASE\\_SUPPORTS\\_NPU}} 默认可上机（真机另授权） \\\\
NTT 路线 & {route}-ntt（见上） \\\\
Golden & liboqs 0.15.0 同输入交叉；\\texttt{{max=0}} \\\\
验收默认 & \\texttt{{-r cpu}} + \\texttt{{SIM\\_DIRECT=1 -r sim}} \\\\
\\bottomrule
\\end{{longtable}}

\\subsection{{目录布局（本目录 vendored）}}

\\begin{{verbatim}}
{name}/
  {name}-实现方案-customspec.tex/.pdf
  STATUS.md
{files}
  CMakeLists.txt  cmake/
  run.sh
\\end{{verbatim}}

晋级来源（只读对照，\\textbf{{禁止运行时外链}}）：
\\dirname{{examples/incubating/ml-kem/ml-kem-1024/{route}-ntt/exp-fips203-mlkem-{op}-{route}-ntt-k4/}}；
Ops12 FIXED \\texttt{{{ops12_tt}}}。

\\section{{数学语义（Alg.{m['alg']}；k=4；N=256；q=3329）}}
\\label{{sec:math}}

\\subsection{{参数与符号}}

\\begin{{itemize}}
  \\item 参数集：\\textbf{{ML-KEM-1024}}（FIPS 203；$k=4$；$d_u=11$；$d_v=5$；相关 $\\eta$ 按算法）。
  \\item 密文长度：$|c|=1568$\,B（$c_1=1408$\,B，$c_2=160$\,B）——加解密/封装路径。
  \\item 公钥 \\texttt{{ek\\_PKE}}：$1568$\,B $=$ ByteEncode$_{{12}}$($\\hat{{t}}$) $\\Vert$ $\\rho$（32\,B）。
\\end{{itemize}}

\\subsection{{输入输出（生产契约）}}

\\begin{{itemize}}
  \\item \\textbf{{输入}}：{m['io_in']}。
  \\item \\textbf{{输出}}：{m['io_out']}。
  \\item 静态 LUT：与 seed 无关的 NTT/INTT 常量表；\\textbf{{不是}}算法中间态。
\\end{{itemize}}

\\subsection{{流水线}}

\\begin{{enumerate}}
  {pipe}
\\end{{enumerate}}

\\textbf{{本阶段不做}}：改 Ops12 源树；多 Host launch 分段交付；本轮未授权前的 NPU$\\times$30 作为门禁。

\\subsection{{Golden（I/O 等价）}}

\\begin{{itemize}}
  \\item 权威：\\texttt{{liboqs}} ML-KEM-1024 / PKE ref（同字节输入）。
  \\item 验收：设备输出 vs golden \\textbf{{max\\_abs\\_diff=0}}（或逐字节 max=0）。
  \\item \\textbf{{禁止}}以「与某探针源码同构」代替 I/O 等价。
\\end{{itemize}}

\\section{{编排与 Launch}}
\\label{{sec:launch}}

\\begin{{verbatim}}
Session (aclrtStream)
  Host H2D: 生产输入 + LUT
  Launch×1  fused kernel   blockDim 见 §AI Core
            设备内完成全链；中间 GM 不落盘
  Host D2H: 仅生产输出
\\end{{verbatim}}

用户入口：
\\begin{{verbatim}}
cd {rel}
bash run.sh -r cpu -v Ascend910B4
SIM_DIRECT=1 bash run.sh -r sim -v Ascend910B4
\\end{{verbatim}}

KEM roundtrip（路线级，非单算子默认）：见 \\texttt{{scripts/}} 下 stable KEM RT 接线
（\\texttt{{KEM\\_KG\\_EXT\\_SEED}} / \\texttt{{EK\\_KEM\\_SRC}} / \\texttt{{M\\_FILE}} / \\texttt{{C\\_SRC}}）。

\\section{{AI Core 规模}}
\\label{{sec:aicore}}

\\begin{{longtable}}{{@{{}}L{{3.2cm}}L{{10cm}}@{{}}}}
\\toprule
项 & 约定 \\\\
\\midrule
{aicore}
\\bottomrule
\\end{{longtable}}

\\section{{数据与同步规划}}
\\label{{sec:sync}}

单 launch 内：CopyIn $\\to$ Compute（含跨核握手，若 MIX）$\\to$ CopyOut。
cube-ntt：CrossCore flag 仅用于 NTT/INTT 矩阵化阶段；\\texttt{{SyncAll}} 不得置于 Wait 环内傻等。
aiv-ntt：无 CrossCore；阶段间 \\texttt{{PipeBarrier}} / 队列同步。

\\subsection{{实现映射（示意）}}

\\begin{{verbatim}}
main.cpp
  -> 分配 GM / H2D
  -> <<<fused kernel>>>   # {m['kernel']}
  -> D2H + verify vs liboqs
\\end{{verbatim}}

CMake 仅链接本目录源 + \\dirname{{library/shared}}；\\textbf{{不得}}出现指向 incubating/graph-tests 的 include 变量。

\\section{{API 表（查阅索引已登记；本轮无新增）}}

字段：API / 分类 / 文档族 / A2 / dtype / 备注。详细查阅见
\\dirname{{library/documents/CANN-AscendC算子开发接口参考-查阅索引.md}}。

\\begin{{longtable}}{{@{{}}L{{3.4cm}}L{{1.6cm}}L{{2.4cm}}L{{1.2cm}}L{{2.0cm}}L{{3.2cm}}@{{}}}}
\\toprule
API & 分类 & 文档 & A2 & dtype & 备注 \\\\
\\midrule
\\endhead
\\apiname{{DataCopy}} & 搬运 & API07 & $\\checkmark$ & int8/16/32 & GM$\\leftrightarrow$UB/L1 \\\\
\\apiname{{TPipe}}/\\apiname{{TQue}}/\\apiname{{TBuf}} & 资源 & API07 & $\\checkmark$ & — & 队列与缓冲 \\\\
\\apiname{{PipeBarrier}} & 同步 & API07 & $\\checkmark$ & — & 同核流水 \\\\
{cube_api_extra}\\apiname{{Mul}}/\\apiname{{Muls}}/\\apiname{{Add}}/\\apiname{{Sub}} & 矢量 & API07 & $\\checkmark$ & int16/32 & Barrett/合并 \\\\
\\apiname{{ShiftLeft}}/\\apiname{{ShiftRight}}/\\apiname{{Cast}} & 矢量 & API07 & $\\checkmark$ & int16/32 & digit/缩位 \\\\
\\bottomrule
\\end{{longtable}}

文档族 \\texttt{{API07}} $=$ 在线文档 ID 前缀 \\texttt{{atlasascendc\\_api\\_07\\_*}}（见查阅索引）。

\\subsection{{评估过但本核未直接暴露的 API}}

\\begin{{itemize}}
  \\item 旧 2-launch SoftSync / GATE flag 4/8/5/7：\\textbf{{否决}}（粘性挂风险；Ops12 已收口）。
  \\item Host 侧 liboqs 密码学原语：仅 golden，不进设备路径。
\\end{{itemize}}

\\section{{覆盖率（数学步骤到设备）}}

\\begin{{longtable}}{{@{{}}L{{4.5cm}}L{{3.5cm}}L{{5.2cm}}@{{}}}}
\\toprule
数学步骤 & 设备覆盖 & 缺口 \\\\
\\midrule
\\endhead
{cov_rows}
Golden vs liboqs & Host 对拍 & 无（max=0） \\\\
\\bottomrule
\\end{{longtable}}

流水线逐步公式见 \\S\\ref{{sec:math}}。主路径目标：\\textbf{{100\\% 设备密码学}}；Host $=$ I/O + launch + 对拍。
标量缺口：无（相对 Ops12 FIXED 基线；本核不引入新标量回退）。

\\section{{验证}}

\\subsection{{单算子（SIM Part A，已绿 2026-09-17）}}

\\begin{{verbatim}}
SIM_DIRECT=1 bash run.sh -r sim -v Ascend910B4
# 期望：verify max=0；Total tick ~= {m['tick']}
# 日志：qa/artifacts/stable-ops12-sim-20260917/
\\end{{verbatim}}

\\subsection{{KEM roundtrip（Part B；KEM 三件套）}}

KeyGen$\\to$Encaps$\\to$Decaps(accept/reject) 与 liboqs 同输入；见路线 INDEX / RT 脚本。
PKE 三件套不强制 RT（本轮用户要求以 KEM RT 为主）。

\\subsection{{NPU}}

本规格记录 incubating 同源参考 $\\Sigma$ Task Duration $\\approx$ \\textbf{{{m['npu']}}}\,$\\mu$s；
\\textbf{{stable 真机门禁待用户另授权}}（卡死哨兵 + 正确性 + lean msprof）。

\\section{{性能}}

\\begin{{itemize}}
  \\item SIM 910B4 Total tick $\\approx$ \\textbf{{{m['tick']}}}（Part~A）。
  \\item NPU 参考 $\\Sigma$ Task Duration $\\approx$ \\textbf{{{m['npu']}}}\,$\\mu$s（incubating×10，910B3）。
  \\item \\textbf{{禁止}}用 host \\texttt{{[wall\\_sec]}} 填性能栏。
\\end{{itemize}}

\\section{{自研注释（强制）}}

实现须遵守 Rule「中文注释」：文件头 / 函数头 / 体内分段（I/O、dtype/形状、阶段意图）。
晋级时相对 incubating 补全注释，不得保留无说明的大段裸代码。

\\section{{不做}}

\\begin{{itemize}}
  \\item 跨目录引用 incubating/graph-tests/thirdparty 业务源码。
  \\item 从 frozen 旧 stable 抄核。
  \\item 未授权时宣称 NPU 交付完成。
\\end{{itemize}}

\\end{{document}}
"""


def main() -> None:
    for route in ("cube", "aiv"):
        for op in (
            "pke-keygen",
            "pke-encrypt",
            "pke-decrypt",
            "kem-keygen",
            "kem-encaps",
            "kem-decaps",
        ):
            name = f"stable-fips203-mlkem-{op}-{route}-ntt-k4"
            d = STABLE / f"{route}-ntt" / name
            tex = d / f"{name}-实现方案-customspec.tex"
            text = render(route, op)
            tex.write_text(text, encoding="utf-8")
            print("wrote", tex.relative_to(ROOT), "lines", text.count("\n") + 1)


if __name__ == "__main__":
    main()
