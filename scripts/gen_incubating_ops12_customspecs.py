#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Generate history-PKE-depth customspecs for incubating Ops12 (1024/512/768 × cube/aiv ×6).

对标 scripts/gen_stable_ops12_customspecs.py 体例；面向 incubating 预研（非 stable 交付语义）。
覆盖：
  examples/incubating/ml-kem/ml-kem-{1024,512,768}/{cube-ntt,aiv-ntt}/exp-*-k{4,2,3}/
"""
from __future__ import annotations

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
INC = ROOT / "examples/incubating/ml-kem"

PARAMS = {
    1024: dict(
        k=4,
        eta1=2,
        eta2=2,
        du=11,
        dv=5,
        ek_pke=1568,
        dk_pke=1536,
        ek_kem=1568,
        dk_kem=3168,
        c=1568,
        c1=1408,
        c2=160,
        a_hat=16,
        suffix="k4",
        ticks_cube={
            "pke-keygen": "1025785",
            "pke-encrypt": "1004762",
            "pke-decrypt": "624690",
            "kem-keygen": "1207416",
            "kem-encaps": "1070149",
            "kem-decaps": "1746413",
        },
        ticks_aiv={
            "pke-keygen": "1275936",
            "pke-encrypt": "1885255",
            "pke-decrypt": "456824",
            "kem-keygen": "1358182",
            "kem-encaps": "1977641",
            "kem-decaps": "2511451",
        },
        npu_cube={
            "pke-keygen": "578.980",
            "pke-encrypt": "574.600",
            "pke-decrypt": "454.360",
            "kem-keygen": "680.560",
            "kem-encaps": "603.460",
            "kem-decaps": "1097.700",
        },
        npu_aiv={
            "pke-keygen": "781.800",
            "pke-encrypt": "1197.180",
            "pke-decrypt": "321.000",
            "kem-keygen": "838.840",
            "kem-encaps": "1252.360",
            "kem-decaps": "1627.720",
        },
    ),
    768: dict(
        k=3,
        eta1=2,
        eta2=2,
        du=10,
        dv=4,
        ek_pke=1184,
        dk_pke=1152,
        ek_kem=1184,
        dk_kem=2400,
        c=1088,
        c1=960,
        c2=128,
        a_hat=9,
        suffix="k3",
        ticks_cube={op: "TBD" for op in (
            "pke-keygen", "pke-encrypt", "pke-decrypt",
            "kem-keygen", "kem-encaps", "kem-decaps",
        )},
        ticks_aiv={op: "TBD" for op in (
            "pke-keygen", "pke-encrypt", "pke-decrypt",
            "kem-keygen", "kem-encaps", "kem-decaps",
        )},
        npu_cube={op: "TBD" for op in (
            "pke-keygen", "pke-encrypt", "pke-decrypt",
            "kem-keygen", "kem-encaps", "kem-decaps",
        )},
        npu_aiv={op: "TBD" for op in (
            "pke-keygen", "pke-encrypt", "pke-decrypt",
            "kem-keygen", "kem-encaps", "kem-decaps",
        )},
    ),
    512: dict(
        k=2,
        eta1=3,
        eta2=2,
        du=10,
        dv=4,
        ek_pke=800,
        dk_pke=768,
        ek_kem=800,
        dk_kem=1632,
        c=768,
        c1=640,
        c2=128,
        a_hat=4,
        suffix="k2",
        ticks_cube={op: "TBD" for op in (
            "pke-keygen", "pke-encrypt", "pke-decrypt",
            "kem-keygen", "kem-encaps", "kem-decaps",
        )},
        ticks_aiv={op: "TBD" for op in (
            "pke-keygen", "pke-encrypt", "pke-decrypt",
            "kem-keygen", "kem-encaps", "kem-decaps",
        )},
        npu_cube={op: "TBD" for op in (
            "pke-keygen", "pke-encrypt", "pke-decrypt",
            "kem-keygen", "kem-encaps", "kem-decaps",
        )},
        npu_aiv={op: "TBD" for op in (
            "pke-keygen", "pke-encrypt", "pke-decrypt",
            "kem-keygen", "kem-encaps", "kem-decaps",
        )},
    ),
}

# Fill known SIM ticks from first smoke (768 aiv kg)
PARAMS[768]["ticks_aiv"]["pke-keygen"] = "760496"

OPS12 = {
    "cube": {
        "pke-keygen": "KG16",
        "pke-encrypt": "EN16",
        "pke-decrypt": "DN16",
        "kem-keygen": "KK07",
        "kem-encaps": "EP07",
        "kem-decaps": "DP07",
    },
    "aiv": {
        "pke-keygen": "AK-G",
        "pke-encrypt": "AE-E",
        "pke-decrypt": "AD-D",
        "kem-keygen": "AK-K",
        "kem-encaps": "AE-P",
        "kem-decaps": "AD-P",
    },
}

OP_META = {
    "pke-keygen": dict(
        alg="13", fips="K-PKE.KeyGen", title="PKE KeyGen",
        kernel_cube="kg_fused_1", kernel_aiv="aiv_pke_keygen",
        files_cube="""  kg_fused_1.cpp
  kg_prep_phase.hpp / kg_compute_phase.hpp / kg_mmad_phase.hpp / kg_aiv_bodies.hpp
  aic_func.hpp / aiv_func.hpp / ntt_vec.hpp / basic.hpp / tiling.h / data_utils.h
  main.cpp / LAYOUT.md / STATUS.md / vendor/
  CMakeLists.txt / cmake/ / run.sh / scripts/""",
        files_aiv="""  aiv_pke_keygen.cpp
  generated/ / data_utils.h / main.cpp / STATUS.md
  CMakeLists.txt / cmake/ / run.sh / scripts/""",
    ),
    "pke-encrypt": dict(
        alg="14", fips="K-PKE.Encrypt", title="PKE Encrypt",
        kernel_cube="enc_fused_1", kernel_aiv="aiv_encrypt",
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
    "pke-decrypt": dict(
        alg="15", fips="K-PKE.Decrypt", title="PKE Decrypt",
        kernel_cube="dn16_decrypt_fused_custom", kernel_aiv="aiv_decrypt",
        files_cube="""  dn16_decrypt_fused_custom.cpp
  prep_device_math.hpp / ntt_device_math.hpp / intt_device_math.hpp / light_cube.hpp
  tiling.h / data_utils.h / main.cpp / LAYOUT.md / STATUS.md
  CMakeLists.txt / cmake/ / run.sh / scripts/""",
        files_aiv="""  aiv_decrypt.cpp
  generated/ / data_utils.h / main.cpp / STATUS.md
  CMakeLists.txt / cmake/ / run.sh / scripts/""",
    ),
    "kem-keygen": dict(
        alg="16", fips=r"ML-KEM.KeyGen\_internal", title="KEM KeyGen",
        kernel_cube="kk_fused_1", kernel_aiv="aiv_kem_keygen",
        files_cube="""  kk_fused_1.cpp
  kg_prep_phase.hpp / kg_compute_phase.hpp / kg_mmad_phase.hpp / kg_aiv_bodies.hpp
  kem_tail_device.hpp / aic_func.hpp / aiv_func.hpp / ntt_vec.hpp / basic.hpp
  tiling.h / data_utils.h / main.cpp / LAYOUT.md / STATUS.md / vendor/
  CMakeLists.txt / cmake/ / run.sh / scripts/""",
        files_aiv="""  aiv_kem_keygen.cpp
  generated/ / data_utils.h / main.cpp / STATUS.md
  CMakeLists.txt / cmake/ / run.sh / scripts/""",
    ),
    "kem-encaps": dict(
        alg="17", fips="ML-KEM.Encaps", title="KEM Encaps",
        kernel_cube="enc_fused_1(+FO)", kernel_aiv="aiv_encaps",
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
    "kem-decaps": dict(
        alg="18", fips="ML-KEM.Decaps", title="KEM Decaps",
        kernel_cube="dp07_decaps_fused_1", kernel_aiv="aiv_decaps",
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

PREAMBLE = r"""\documentclass[UTF8,a4paper,11pt]{ctexart}
\usepackage{amsmath,amssymb,booktabs,geometry,hyperref,longtable,array,seqsplit}
\geometry{margin=2.2cm}
\newcolumntype{L}[1]{>{\raggedright\arraybackslash}p{#1}}
\newcommand{\apiname}[1]{\texttt{\seqsplit{#1}}}
\newcommand{\dirname}[1]{\texttt{\seqsplit{#1}}}
\hypersetup{colorlinks=true,linkcolor=blue,urlcolor=blue}
"""


def tex_tt(s: str) -> str:
    return s.replace("\\", "\\textbackslash{}").replace("_", "\\_").replace("#", "\\#")


def pipeline(op: str, p: dict) -> list[str]:
    k, eta1, eta2, du, dv = p["k"], p["eta1"], p["eta2"], p["du"], p["dv"]
    ahat = p["a_hat"]
    if op == "pke-keygen":
        return [
            rf"$G(d\Vert k)\to(\rho,\sigma)$（设备；域分离 $k={k}$）",
            rf"$\mathrm{{SampleNTT}}(\rho)\to\hat{{A}}$（$k^2={ahat}$ 个 poly）",
            rf"$\mathrm{{PRF}}+\mathrm{{CBD}}_{{\eta_1={eta1}}}\to s,e$（再 NTT 得 $\hat{{s}},\hat{{e}}$）",
            rf"矩阵乘：$\hat{{t}}\leftarrow\hat{{A}}\circ\hat{{s}}+\hat{{e}}$",
            rf"ByteEncode$_{{12}}$ 写出 $\texttt{{ek\_PKE}}=\mathrm{{ByteEncode}}(\hat{{t}})\Vert\rho$、$\texttt{{dk\_PKE}}=\mathrm{{ByteEncode}}(\hat{{s}})$",
        ]
    if op == "pke-encrypt":
        return [
            rf"设备 ByteDecode$_{{12}}$(\texttt{{ek}})$\to\hat{{t}}$；$\rho\leftarrow$ ek 尾 32\,B",
            rf"$\mathrm{{SampleNTT}}(\rho)\to\hat{{A}}$；$\mathrm{{PRF}}+\mathrm{{CBD}}_{{\eta_1={eta1}}}/\mathrm{{CBD}}_{{\eta_2={eta2}}}(r)\to y\Vert e_1\Vert e_2$",
            rf"$\hat{{y}}\leftarrow\mathrm{{NTT}}(y)$；内积得 $\hat{{u}},\mathrm{{tr}}$",
            rf"$u\leftarrow\mathrm{{INTT}}(\hat{{u}})+e_1$；$v\leftarrow\mathrm{{INTT}}(\mathrm{{tr}})+e_2+\mu(m)$",
            rf"$c_1\leftarrow\mathrm{{ByteEncode}}_{{{du}}}(\mathrm{{Compress}}_{{{du}}}(u))$；"
            rf"$c_2\leftarrow\mathrm{{ByteEncode}}_{{{dv}}}(\mathrm{{Compress}}_{{{dv}}}(v))$",
        ]
    if op == "pke-decrypt":
        return [
            rf"ByteDecode$_{{12}}$(\texttt{{dk}})$\to\hat{{s}}$；拆 $c=c_1\Vert c_2$",
            rf"Decompress$_{{{du}}}/{dv}$ + ByteDecode $\to u,v$",
            r"$w\leftarrow v-\mathrm{INTT}(\langle\hat{s},\mathrm{NTT}(u)\rangle)$",
            r"$m\leftarrow\mathrm{Compress}_{1}(w)$ 写出 32\,B",
        ]
    if op == "kem-keygen":
        return [
            r"内嵌 Alg.13 PKE KeyGen 得 \texttt{ek\_PKE}/\texttt{dk\_PKE}",
            r"设备 $H(\texttt{ek\_PKE})$；拼 \texttt{ek\_kem}/\texttt{dk\_kem}（含 $z$ 尾）",
            r"Host 仅 H2D $d\Vert z$+LUT，D2H 密钥对",
        ]
    if op == "kem-encaps":
        return [
            r"FO：$(\bar{K},r)\leftarrow G(m\Vert H(\texttt{ek}))$（设备）",
            r"内嵌 Alg.14 Encrypt（coins=$r$）得密文 $c$",
            r"写出共享密钥 $K$；禁 Host 代算 $c$/$K$",
        ]
    # kem-decaps
    return [
        r"拆 \texttt{dk}；Alg.15 Decrypt $\to m'$",
        r"重加密对照 + FO 常数时间选择 $K$/$\bar{K}$（accept/reject）",
        r"单 Host launch 全链；中间态不落盘",
    ]


def io_contract(op: str, p: dict) -> tuple[str, str]:
    if op == "pke-keygen":
        return (
            r"\texttt{d.bin}/SEED\_D（确定性种子）+ 静态 NTT LUT",
            rf"\texttt{{ek\_pke.bin}}（{p['ek_pke']}\,B）+ \texttt{{dk\_pke.bin}}（{p['dk_pke']}\,B）",
        )
    if op == "pke-encrypt":
        return (
            rf"\texttt{{ek\_pke}}({p['ek_pke']}\,B)+\texttt{{m}}(32\,B)+\texttt{{r}}/coins(32\,B)+静态 LUT",
            rf"\textbf{{仅}} \texttt{{c.bin}}（{p['c']}\,B=$c_1\Vert c_2$）",
        )
    if op == "pke-decrypt":
        return (
            rf"\texttt{{dk\_pke}}({p['dk_pke']}\,B)+\texttt{{c}}({p['c']}\,B)+静态 LUT",
            r"\textbf{仅} \texttt{m.bin}（32\,B）",
        )
    if op == "kem-keygen":
        return (
            r"\texttt{dz.bin}=$d\Vert z$（64\,B）+ 静态 LUT",
            rf"\texttt{{ek\_kem}}({p['ek_kem']}\,B)+\texttt{{dk\_kem}}({p['dk_kem']}\,B）",
        )
    if op == "kem-encaps":
        return (
            rf"\texttt{{ek\_kem}}({p['ek_kem']}\,B)+消息 $m$（32\,B）+ 静态 LUT",
            rf"\texttt{{c}}({p['c']}\,B)+\texttt{{K}}(32\,B）",
        )
    return (
        rf"\texttt{{dk\_kem}}({p['dk_kem']}\,B)+\texttt{{c}}({p['c']}\,B)+静态 LUT",
        r"\texttt{K}(32\,B)（accept/reject 由 FO 选择）",
    )


def render(param: int, route: str, op: str) -> str:
    p = PARAMS[param]
    om = OP_META[op]
    k = p["k"]
    suf = p["suffix"]
    name = f"exp-fips203-mlkem-{op}-{route}-ntt-{suf}"
    rel = f"examples/incubating/ml-kem/ml-kem-{param}/{route}-ntt/{name}/"
    route_cn = (
        "MIX Cube / CrossCore（cube-ntt）"
        if route == "cube"
        else "纯 AIV / 禁 Cube·CrossCore（aiv-ntt）"
    )
    files = om["files_cube"] if route == "cube" else om["files_aiv"]
    pipe_items = "\n  ".join(rf"\item {x}" for x in pipeline(op, p))
    io_in, io_out = io_contract(op, p)
    tick = (p["ticks_cube"] if route == "cube" else p["ticks_aiv"])[op]
    npu = (p["npu_cube"] if route == "cube" else p["npu_aiv"])[op]
    ops12 = OPS12[route][op]
    kernel = om["kernel_cube"] if route == "cube" else om["kernel_aiv"]
    ktype = "KERNEL_TYPE_MIX_AIC_1_2" if route == "cube" else "KERNEL_TYPE_AIV_ONLY"
    kernel_tt = tex_tt(kernel)
    ktype_tt = tex_tt(ktype)
    ops12_tt = tex_tt(ops12)

    cube_api_extra = (
        r"""
\apiname{Nd2Nz}/\apiname{LoadData}/\apiname{Mmad}/\apiname{Fixpipe} & Cube & API07 & $\checkmark$ & int8$\to$int32 & 封装 \texttt{AicMmad}；NTT/INTT 矩阵化 \\
\apiname{CrossCoreSetFlag}/\apiname{CrossCoreWaitFlag} & 同步 & API07 & $\checkmark$ & — & modeId=0x2；flag$\in\{1,2,3\}$ \\
"""
        if route == "cube"
        else r"""
\apiname{GatherMask}/\apiname{Gather} & 矢量 & API07 & $\checkmark$ & int16/32 & aiv-ntt 蝶形；cube 路线 NTT 段禁用 \\
"""
    )

    aicore = (
        rf"""核类型 & \texttt{{KERNEL\_TYPE\_MIX\_AIC\_1\_2}} \\
计划核数 & \texttt{{aicore=1}}（串行占用 1 颗 AI Core）；Host \textbf{{launch=1}} \\
AIC:AIV & 1 AIC + 2 AIV（同核 MIX） \\
数据划分 & 单 launch 全链；$k={k}$ poly 在 AIV 间按阶段分片 \\
选型理由 & 对齐 Ops12 FIXED 1-launch；减少 Host 粘性挂风险 \\"""
        if route == "cube"
        else rf"""核类型 & \texttt{{KERNEL\_TYPE\_AIV\_ONLY}} \\
计划核数 & \texttt{{aiv=1}}；Host \textbf{{launch=1}} \\
AIC:AIV & 无 Cube；单 Vector 核跑全链 \\
数据划分 & 单 AIV 顺序完成 SampleNTT/CBD/NTT/INTT/打包（$k={k}$） \\
选型理由 & 对齐 Ops12 aiv-kem-vector-sim 1-launch；与 cube 对照 \\"""
    )

    cov_rows = "\n".join(
        rf"步骤 {i+1}（流水线） & 设备 AscendC & 100\%（相对 Ops12 FIXED 语义） \\"
        for i, _ in enumerate(pipeline(op, p))
    )

    tick_note = (
        rf"SIM Total tick（已测）$\approx$ \\textbf{{{tick}}}"
        if tick != "TBD"
        else r"SIM Total tick：\textbf{待 Part~A 登记}（本规格预留栏）"
    )
    npu_note = (
        rf"NPU $\\Sigma$ Task Duration 参考 $\\approx$ \\textbf{{{npu}}}~$\\mu$s"
        if npu != "TBD"
        else r"NPU $\Sigma$ Task Duration：\textbf{待真机登记}（本轮默认门禁为 CPU+SIM）"
    )

    src_note = (
        rf"由 ML-KEM-1024 Ops12 {{\\ttfamily {route}-ntt}} 按参数组派生（见 "
        r"\dirname{docs/engineering/ops12-derive-512-768-playbook.md}）。"
        if param != 1024
        else r"同源对照 Ops12 FIXED；自包含重写进 incubating。"
    )

    eta_note = (
        rf"特别注意：ML-KEM-512 的 KeyGen/Encrypt 噪声 $\\eta_1={p['eta1']}$（PRF 单 poly "
        rf"{(p['eta1'] * 256) // 4}\\,B）；$\\eta_2={p['eta2']}$。"
        if param == 512
        else rf"$\\eta_1={p['eta1']}$，$\\eta_2={p['eta2']}$（与 1024 同系时为 2）。"
    )

    return f"""% {name} — ML-KEM-{param} {om['title']} · {route}-ntt 预研规格（详版 · history-PKE 深度）
% 编译：bash scripts/xelatex-clean.sh {rel}{name}-实现方案-customspec.tex
% 体例对齐：scripts/gen_stable_ops12_customspecs.py / history-stable-fips203-mlkem-pke-keygen-k4
{PREAMBLE}\\title{{{name}\\\\ML-KEM-{param} {om['title']} · {route}-ntt 预研规格}}
\\author{{ascendc 工程（incubating 预研）}}
\\date{{2026-09-17}}
\\begin{{document}}
\\maketitle
\\begin{{abstract}}
本文档描述 \\textbf{{预研算子}} \\dirname{{{rel}}}：
在 \\textbf{{Atlas A2 / Ascend910B4（SIM）}} 上以 AscendC 实现
FIPS~203 \\textbf{{Algorithm {om['alg']}}}（{om['fips']}；参数组 \\textbf{{ML-KEM-{param}}}，$k={k}$）。

\\textbf{{路线}}：{route_cn}。{src_note}
对照 FIXED \\texttt{{{ops12_tt}}}。

\\textbf{{生产 I/O}}：
\\begin{{itemize}}
  \\item \\textbf{{输入}}：{io_in}。
  \\item \\textbf{{输出}}：{io_out}。
  \\item \\textbf{{禁止}}将 $\\hat{{A}}$、$\\hat{{s}}$、$u$、$v$、中间 FO 态等以 \\texttt{{.bin}} 落盘到 \\texttt{{input/}}/\\texttt{{output/}}，或经 Host 代算冒充设备输出。
\\end{{itemize}}

\\textbf{{自包含原则}}：AscendC / Host 脚本 \\textbf{{全部 vendored 于本目录}}。
\\textbf{{唯一允许的外部代码依赖}}：仓库 \\dirname{{library/shared/}} + 仓库 \\texttt{{scripts/}} CANN 运行壳。
\\textbf{{禁止}}编译期/运行时指向 \\dirname{{graph-tests/}}、\\dirname{{ascendc-tests/}}、\\dirname{{thirdparty/}}、其它 \\texttt{{exp-*}}/\\texttt{{stable-*}}、\\textbf{{frozen 旧树}}（frozen 仅作参数对照，不可运行时外链）。

\\textbf{{设备 Launch}}：Host \\textbf{{1}} 次（单融合核）。中间 GM \\textbf{{仅设备内 handoff}}，不落盘。
{tick_note}；{npu_note}。

本轮默认门禁：\\texttt{{-r cpu}} + \\texttt{{SIM\\_DIRECT=1 -r sim}}；NPU 另授权。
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
\\dirname{{library/shared/keccak\\_f1600\\_kernel/}} & Keccak-f[1600] \\\\
\\dirname{{library/shared/}} & 公共头（byte codec 等） \\\\
仓库 \\texttt{{scripts/}} & \\texttt{{env.sh}} / \\texttt{{sim\\_env.sh}} / \\texttt{{runtime\\_env.sh}} \\\\
CANN / tikicpulib & 工具链与 CAModel 仿真 \\\\
\\bottomrule
\\end{{longtable}}

\\subsection{{禁止的外部依赖与不安全 I/O}}

\\begin{{itemize}}
  \\item graph-tests / ascendc-tests / thirdparty / frozen 旧 incubating 的编译期 include 或 Python import。
  \\item liboqs 作为 \\textbf{{生产运行时依赖}}（仅作 golden/KAT/roundtrip \\textbf{{外层}}对照）。
  \\item 将算法中间态写成 \\texttt{{input/*.bin}} / \\texttt{{output/*.bin}} 作为交付契约。
  \\item Host 对拍以外的密码学计算写回 \\texttt{{output/}} 冒充设备结果。
  \\item prep$\\leftrightarrow$compute 之间 D2H 再 H2D 中转中间态（本预研为单 launch）。
\\end{{itemize}}

\\subsection{{唯一实现路径}}

\\begin{{longtable}}{{@{{}}L{{4.2cm}}L{{8.8cm}}@{{}}}}
\\toprule
组件 & 锁定配置 \\\\
\\midrule
核入口 & \\texttt{{{kernel_tt}}}；\\texttt{{{ktype_tt}}} \\\\
Host launch & \\textbf{{1}} \\\\
NTT 路线 & {route}-ntt \\\\
Golden & liboqs 0.15.0 同输入交叉；\\texttt{{max=0}}；\\texttt{{--param {param}}} \\\\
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

\\section{{数学语义（Alg.{om['alg']}；k={k}；N=256；q=3329）}}
\\label{{sec:math}}

\\subsection{{参数与符号}}

\\begin{{itemize}}
  \\item 参数集：\\textbf{{ML-KEM-{param}}}（FIPS 203；$k={k}$；$d_u={p['du']}$；$d_v={p['dv']}$）。
  \\item {eta_note}
  \\item $\\hat{{A}}$：SampleNTT 次数 $k^2={p['a_hat']}$。
  \\item 密文长度：$|c|={p['c']}$\\,B（$c_1={p['c1']}$\\,B，$c_2={p['c2']}$\\,B）——加解密/封装路径。
  \\item 公钥 \\texttt{{ek\\_PKE}}：{p['ek_pke']}\\,B $=$ ByteEncode$_{{12}}$($\\hat{{t}}$) $\\Vert$ $\\rho$（32\\,B）。
  \\item 私钥 \\texttt{{dk\\_PKE}}：{p['dk_pke']}\\,B；\\texttt{{dk\\_kem}}：{p['dk_kem']}\\,B（含 $H(\\texttt{{ek}})$ 与 $z$）。
\\end{{itemize}}

\\subsection{{输入输出（生产契约）}}

\\begin{{itemize}}
  \\item \\textbf{{输入}}：{io_in}。
  \\item \\textbf{{输出}}：{io_out}。
  \\item 静态 LUT：与 seed 无关的 NTT/INTT 常量表；\\textbf{{不是}}算法中间态。
\\end{{itemize}}

\\subsection{{流水线}}

\\begin{{enumerate}}
  {pipe_items}
\\end{{enumerate}}

\\textbf{{本阶段不做}}：未授权 NPU$\\times$N 作为门禁；跨参数组混编；把 frozen 旧树解冻当默认上机路径。

\\subsection{{Golden（I/O 等价）}}

\\begin{{itemize}}
  \\item 权威：\\texttt{{liboqs}} ML-KEM-{param}（\\texttt{{liboqs\\_kem\\_fixture.py --param {param}}} / \\texttt{{liboqs\\_kem\\_ref}}）。
  \\item 验收：设备输出 vs golden \\textbf{{max\\_abs\\_diff=0}}（逐字节 max=0）。
  \\item \\textbf{{禁止}}以「与某探针源码同构」代替 I/O 等价。
  \\item 若仓库暂无专用 \\texttt{{liboqs\\_pke\\_ref}} 于本参数组：允许经 KEM fixture 切片 / FO 同字节路径造 PKE 向量，但须在 STATUS 标明，且最终仍 vs liboqs 字节一致。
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

KEM roundtrip（路线级）：
\\texttt{{MLKEM\\_PARAM={param}}} + \\texttt{{scripts/stable\\_kem\\_liboqs\\_roundtrip.sh}}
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
cube-ntt：CrossCore flag 仅用于 NTT/INTT 矩阵化；\\texttt{{SyncAll}} 不得置于 Wait 环内傻等。
aiv-ntt：无 CrossCore；阶段间 \\texttt{{PipeBarrier}} / 队列同步。

$k={k}$ 时 CBD/Â 分片须与 poly 行数一致（KeyGen：$2k$ 行 $s\\Vert e$；Â：$k^2$ poly）。
ML-KEM-512 须使用 CBD$_{{\\eta=3}}$ 路径（非 $\\eta=2$ LUT）。

\\subsection{{实现映射（示意）}}

\\begin{{verbatim}}
main.cpp
  -> 分配 GM / H2D
  -> <<<fused kernel>>>   # {kernel}
  -> D2H + verify vs liboqs
\\end{{verbatim}}

CMake 仅链接本目录源 + \\dirname{{library/shared}}。

\\section{{API 表（查阅索引已登记；本轮无新增）}}

字段：API / 分类 / 文档族 / A2 / dtype / 备注。详见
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

\\subsection{{评估过但本核未直接暴露的 API}}

\\begin{{itemize}}
  \\item 旧 2-launch SoftSync / GATE：\\textbf{{否决}}（粘性挂风险）。
  \\item Host 侧 liboqs 原语：仅 golden。
\\end{{itemize}}

\\section{{覆盖率（数学步骤到设备）}}

\\begin{{longtable}}{{@{{}}L{{4.5cm}}L{{3.5cm}}L{{5.2cm}}@{{}}}}
\\toprule
数学步骤 & 设备覆盖 & 缺口 \\\\
\\midrule
\\endhead
{cov_rows}
Golden vs liboqs & Host 对拍 & 无（目标 max=0） \\\\
\\bottomrule
\\end{{longtable}}

主路径目标：\\textbf{{100\\% 设备密码学}}；Host $=$ I/O + launch + 对拍。

\\section{{验证}}

\\subsection{{单算子（CPU + SIM Part A）}}

\\begin{{verbatim}}
bash run.sh -r cpu -v Ascend910B4
SIM_DIRECT=1 bash run.sh -r sim -v Ascend910B4
# 期望：verify max=0；用例根无 stray dump
\\end{{verbatim}}

\\subsection{{KEM roundtrip（Part B；KEM 三件套）}}

KeyGen$\\to$Encaps$\\to$Decaps(accept/reject) 与 liboqs 同输入。

\\subsection{{NPU}}

默认 \\textbf{{非本轮门禁}}；真机须用户授权。上机后登记 $\\Sigma$ Task Duration；\\textbf{{禁止}}用 host wall 填性能栏。
吞吐（ops/s）见 TODO \\texttt{{T-npu-throughput}}。

\\section{{性能}}

\\begin{{itemize}}
  \\item SIM tick：{tick}（TBD 表示尚未 Part~A 定稿）。
  \\item NPU $\\Sigma$µs：{npu}（TBD 表示尚未真机）。
  \\item \\textbf{{禁止}}用 host \\texttt{{[wall\\_sec]}} 填性能栏。
\\end{{itemize}}

\\section{{自研注释（强制）}}

实现须遵守 Rule「中文注释」：文件头 / 函数头 / 体内分段（I/O、dtype/形状、阶段意图、与 $k={k}$ 相关的分片）。

\\section{{不做}}

\\begin{{itemize}}
  \\item 跨目录引用 graph-tests / thirdparty / frozen 业务源码。
  \\item 把简骨架 customspec 当作终态（本文件为详版）。
  \\item 未授权时宣称 NPU 交付完成。
\\end{{itemize}}

\\end{{document}}
"""


def main() -> None:
    ops = (
        "pke-keygen",
        "pke-encrypt",
        "pke-decrypt",
        "kem-keygen",
        "kem-encaps",
        "kem-decaps",
    )
    n = 0
    for param in (1024, 512, 768):
        p = PARAMS[param]
        suf = p["suffix"]
        for route in ("cube", "aiv"):
            for op in ops:
                name = f"exp-fips203-mlkem-{op}-{route}-ntt-{suf}"
                d = INC / f"ml-kem-{param}" / f"{route}-ntt" / name
                if not d.is_dir():
                    print("SKIP missing", d.relative_to(ROOT))
                    continue
                tex = d / f"{name}-实现方案-customspec.tex"
                text = render(param, route, op)
                tex.write_text(text, encoding="utf-8")
                n += 1
                print("wrote", tex.relative_to(ROOT), "lines", text.count("\n") + 1)
    print("TOTAL", n)


if __name__ == "__main__":
    main()
