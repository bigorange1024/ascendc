#!/usr/bin/env python3
"""950 基本流程图：复用 910 O2 画图语法（菱形居中、右栏循环、蓝回边、中文）。"""
from __future__ import annotations

import render_opt_flow as R

EDGE = R.EDGE


def render_opt_map():
    """Encaps 设备主路径总览（带 O 角标）；请求循环用菱形。"""
    c = R.roomy(2200, 3800, "950 Encaps 主路径总览（对应正文 O1–O9）")
    cx, lx, rail = 520, 1250, 90

    c.add("s", "oval", cx, 110, "开始")
    c.place_below(
        "h",
        "box",
        "s",
        "Host：一次传入 B 条请求\nACL launch，blocks≈min(B,56)",
        cx=cx,
        opt=1,
    )
    c.down("s", "h")
    c.place_below("bid", "box", "h", "bid ← GetBlockIdx()\n取本核负责的请求集合", cx=cx, opt=1)
    c.down("h", "bid")
    c.place_below("d0", "dia", "bid", "还有未处理请求 r ?", cx=cx)
    c.down("bid", "d0")

    keys = c.loop_right(
        "d0",
        [
            ("g", "G/H/PRF：Keccak RegTensor\n（keccak_*）", 2),
            ("n", "噪声：CBD；可选 Cube 正向 NTT\n（encnoise / noise_cube）", 3),
            ("t", "ŷ ← NttVf(y)\n（mlkem_ntt_vf）", 2),
            ("m", "û ← Σ_j Basemul(Â[p,j], ŷ[j])\n（basemul / matrix_dot）", 2),
            ("c1", "u,v ← InttVf；Compress/Encode\n（codec_vf）", 2),
            ("w", "写出 c‖K 到请求 r 的 GM 条带", 1),
        ],
        lx=lx,
        rail=rail,
        back_lab="下一请求 r",
        yes_lab="是",
    )

    last_bot = max(c.n[k].bot() for k in keys)
    c.add("sync", "box", cx, last_bot + EDGE + 60, "Synchronize\nHost 取回结果", opt=1)
    R.no_down(c, "d0", "sync")
    c.place_below("e", "oval", "sync", "结束", cx=cx)
    c.down("sync", "e")

    y = c.legend(
        [
            (1, "批调度 O1", "一次 launch 摊启动税；按 r 循环"),
            (2, "RegTensor 热路径", "Keccak / NTT / basemul / codec"),
            (3, "噪声旁路 O6", "CBD 在 AIV；正向 NTT 可走 Cube"),
        ],
        c.n["e"].bot() + 48,
    )
    c.save(["fig-950-opt-map"], y)


def render_arch():
    """Host→设备调用链：标准流程图。"""
    c = R.roomy(1600, 2300, "950 调用链：Host 编排到设备核")
    cx = 520
    c.add("s", "oval", cx, 110, "开始")
    c.place_below("a", "box", "s", "Host：准备 B 条请求缓冲\n（计时外）", cx=cx, opt=1)
    c.down("s", "a")
    c.place_below(
        "b",
        "box",
        "a",
        "按算子选择 launch 序列\nmatrix / noise / flow / decrypt…",
        cx=cx,
        opt=1,
    )
    c.down("a", "b")
    c.place_below(
        "c",
        "box",
        "b",
        "ACLRT_LAUNCH_KERNEL\nblocks ← min(B, AIV数)",
        cx=cx,
        opt=1,
    )
    c.down("b", "c")
    c.place_below("d", "box", "c", "设备核执行\n（分核 / 热路径见后文）", cx=cx, opt=2)
    c.down("c", "d")
    c.place_below("e", "box", "d", "aclrtSynchronize\nD2H / 擦除", cx=cx, opt=1)
    c.down("d", "e")
    c.place_below("f", "oval", "e", "结束", cx=cx)
    c.down("e", "f")
    y = c.legend(
        [
            (1, "Host / ACL", "编排、launch、同步"),
            (2, "设备核", "AIV 主核；噪声可 MIX"),
        ],
        c.n["f"].bot() + 48,
    )
    c.save(["fig-950-arch"], y)


def render_batch():
    """independent_batch 分核：与 alg:950-batch 同序。"""
    c = R.roomy(2200, 3400, "950 independent_batch 分核（alg:950-batch）")
    cx, lx, rail = 520, 1300, 100

    c.add("s", "oval", cx, 110, "开始")
    c.place_below(
        "in",
        "box",
        "s",
        "读 tiling：B, blocks b, tileRequests T\n绑定 GM 输入/输出基址",
        cx=cx,
        opt=1,
    )
    c.down("s", "in")
    c.place_below("bid", "box", "in", "bid ← GetBlockIdx()", cx=cx, opt=1)
    c.down("in", "bid")

    # 早退：bid ≥ B
    c.place_below("d0", "dia", "bid", "bid ≥ B ?", cx=cx)
    c.down("bid", "d0")
    ret_t = "return"
    ret_rw, ret_rh = c.measure(ret_t)
    c.add("ret", "box", 160, c.n["d0"].cy, ret_t, rw=ret_rw, rh=ret_rh)
    mid = (c.n["ret"].right() + c.n["d0"].left()) / 2
    c.poly(
        [
            (c.n["d0"].left(), c.n["d0"].cy),
            (mid, c.n["d0"].cy),
            (mid, c.n["ret"].cy),
            (c.n["ret"].right(), c.n["ret"].cy),
        ],
        (-1, 0),
        lab="是",
        lab_at=(c.n["d0"].left() - 56, c.n["d0"].cy - 28),
    )

    # 否 → 初始化 tile，进入 tile 循环菱形
    c.place_below("tinit", "box", "d0", "tile ← bid·T", cx=cx, opt=1)
    R.no_down(c, "d0", "tinit")
    c.place_below("dt", "dia", "tinit", "tile < B ?", cx=cx)
    c.down("tinit", "dt")

    keys = c.loop_right(
        "dt",
        [
            ("t1", "for s ← 0..T−1\nr ← tile+s（r≥B 则 break）", 1),
            ("t2", "ProcessOneRequest(r)\n基址 += r·Stride\n调用 RegTensor 积木", 2),
            ("t3", "tile ← tile + b·T", 1),
        ],
        lx=lx,
        rail=rail,
        back_lab="下一 tile",
        yes_lab="是",
    )

    last = c.n[keys[-1]]
    cy_e = max(c.n["dt"].bot(), last.bot()) + EDGE + 80
    c.add("e", "oval", cx, cy_e, "结束")
    R.no_down(c, "dt", "e")
    # return 也汇入结束
    c.poly(
        [
            (c.n["ret"].cx, c.n["ret"].bot()),
            (c.n["ret"].cx, c.n["e"].cy),
            (c.n["e"].left(), c.n["e"].cy),
        ],
        (1, 0),
    )

    y = c.legend(
        [
            (1, "分核 / tiling", "bid 与 tile 决定本核请求子集"),
            (2, "单请求处理", "见热路径 / NTT 等图"),
        ],
        c.n["e"].bot() + 48,
    )
    c.save(["fig-950-batch"], y)


def render_reg():
    """单请求热路径：标准流程 + 基乘 p 循环。"""
    c = R.roomy(2100, 3400, "950 单请求热路径 ProcessOneRequest（Encaps）")
    cx, lx, rail = 520, 1250, 90

    c.add("s", "oval", cx, 110, "开始（请求 r）")
    c.place_below("ld", "box", "s", "LoadAlign：从 GM 条带载入 ek、m 等", cx=cx, opt=1)
    c.down("s", "ld")
    c.place_below(
        "kh",
        "box",
        "ld",
        "Keccak RegTensor：G(H(ek)‖m)\n得 K 与 coins",
        cx=cx,
        opt=2,
    )
    c.down("ld", "kh")
    c.place_below(
        "cb",
        "box",
        "kh",
        "CBD 采样 y,e1,e2\n（可来自噪声核缓存）",
        cx=cx,
        opt=2,
    )
    c.down("kh", "cb")
    c.place_below("nt", "box", "cb", "ŷ ← NttVf(y)\n寄存器 7 级蝶形", cx=cx, opt=2)
    c.down("cb", "nt")

    c.place_below("dp", "dia", "nt", "p < k ?", cx=cx)
    c.down("nt", "dp")
    keys = c.loop_right(
        "dp",
        [
            ("bm", "acc ← Σ_j BasemulVf(Â[p,j], ŷ[j])\nMont + ζ（RegTensor）", 2),
            ("pi", "p ← p + 1", 0),
        ],
        lx=lx,
        rail=rail,
        back_lab="下一 p",
    )
    last = c.n[keys[-1]]
    cy_iv = max(c.n["dp"].bot(), last.bot()) + EDGE + 60
    iv_t = "InttVf(û)；+e1 得 u\nv 路径同构"
    _, iv_rh = c.measure(iv_t)
    c.add("iv", "box", cx, cy_iv + iv_rh, iv_t, opt=2)
    R.no_down(c, "dp", "iv")
    c.place_below(
        "co",
        "box",
        "iv",
        "Compress / Encode（codec_vf）\n拼 c",
        cx=cx,
        opt=2,
    )
    c.down("iv", "co")
    c.place_below("st", "box", "co", "StoreAlign：写出 c‖K 到 GM", cx=cx, opt=1)
    c.down("co", "st")
    c.place_below("e", "oval", "st", "结束", cx=cx)
    c.down("st", "e")

    y = c.legend(
        [
            (1, "GM 进出", "LoadAlign / StoreAlign"),
            (2, "RegTensor 积木", "中间量停在向量寄存器通道"),
        ],
        c.n["e"].bot() + 48,
    )
    c.save(["fig-950-reg"], y)


def render_ntt():
    """NTT：与 910 O2 同构的 stage 循环图。"""
    c = R.roomy(2200, 3400, "950 NTT：MlKemNttVF 寄存器蝶形（alg:950-ntt）")
    cx, lx, rail = 500, 1250, 100

    c.add("s", "oval", cx, 110, "开始")
    c.place_below(
        "in",
        "box",
        "s",
        "输入：UB 上 poly[256]\nζ 表；方向 inv",
        cx=cx,
        opt=2,
    )
    c.down("s", "in")
    c.place_below("st0", "box", "in", "stage ← 0", cx=cx)
    c.down("in", "st0")
    c.place_below("d", "dia", "st0", "stage ≤ 6 ?", cx=cx)
    c.down("st0", "d")

    keys = c.loop_right(
        "d",
        [
            ("ch", "for chunk ∈ {0,64}\nArange → 下标 (i,j)", 2),
            ("ga", "Gather(a,b)；LoadAlign(ω)", 2),
            (
                "bf",
                "正向 CT：t=mont(b·ω)；b=a−t；a=a+t\n逆向 GS：含入口 ×1441 mont",
                2,
            ),
            ("f6", "若 stage=6：融合 Barrett\n+ canonical 写回", 2),
            ("inc", "stage ← stage + 1", 0),
        ],
        lx=lx,
        rail=rail,
        back_lab="下一 stage",
    )
    last = c.n[keys[-1]]
    cy_out = last.bot() + EDGE + 60
    out_t = "输出：canonical poly[256]"
    _, out_rh = c.measure(out_t)
    c.add("out", "box", cx, cy_out + out_rh, out_t, opt=2)
    R.no_down(c, "d", "out")
    c.place_below(
        "note",
        "box",
        "out",
        "对照 Tag5T：AIV 编码 → AIC MMAD → AIV merge\n本路径全程 AIV RegTensor",
        cx=cx,
        opt=0,
    )
    c.down("out", "note")
    c.place_below("e", "oval", "note", "结束", cx=cx)
    c.down("note", "e")

    y = c.legend(
        [
            (2, "寄存器蝶形", "MlKemStageNttVF / RegisterNttVF"),
        ],
        c.n["e"].bot() + 48,
    )
    c.save(["fig-950-ntt"], y)


def render_noise():
    """噪声：菱形分支 → AIV-only 或 MIX(AIV∥AIC) → 汇合。"""
    c = R.roomy(2200, 3000, "950 噪声核：CBD 与可选 Cube 正向 NTT")
    cx = 700
    lx, rx = 320, 1200

    c.add("s", "oval", cx, 110, "开始")
    c.place_below("h", "box", "s", "Host launch\nencnoise / noise_cube", cx=cx, opt=1)
    c.down("s", "h")
    c.place_below("d", "dia", "h", "启用 Cube 噪声 NTT？\n（mode 2/4）", cx=cx)
    c.down("h", "d")

    # NO → 仅 AIV CBD（左下，再汇合）
    only_t = "仅 AIV：PRF → CBD\n噪声留在系数域"
    only_rw, only_rh = c.measure(only_t)
    c.add("only", "box", lx, 520, only_t, rw=only_rw, rh=only_rh, opt=2)
    c.poly(
        [
            (c.n["d"].left(), c.n["d"].cy),
            (c.n["only"].cx, c.n["d"].cy),
            (c.n["only"].cx, c.n["only"].top()),
        ],
        (0, 1),
        lab="否",
        lab_at=(c.n["d"].left() - 50, c.n["d"].cy - 28),
    )

    # YES → MIX：AIV + AIC 两框
    aiv_t = "AIV：SoA Keccak PRF\nCBD / PackTile\n（RegTensor）"
    aic_t = "AIC：LoadData\nMmad(m×64×128)\nFixpipe → UB"
    aiv_rw, aiv_rh = c.measure(aiv_t)
    aic_rw, aic_rh = c.measure(aic_t)
    c.add("aiv", "box", rx, 480, aiv_t, rw=aiv_rw, rh=aiv_rh, opt=2)
    c.add("aic", "box", rx, 700, aic_t, rw=aic_rw, rh=aic_rh, opt=3)
    c.poly(
        [
            (c.n["d"].right(), c.n["d"].cy),
            (c.n["aiv"].cx, c.n["d"].cy),
            (c.n["aiv"].cx, c.n["aiv"].top()),
        ],
        (0, 1),
        lab="是",
        lab_at=(c.n["d"].right() + 14, c.n["d"].cy - 28),
    )
    c.down("aiv", "aic")

    x_t = "CrossCore 同步\nPack 与 CubeTile 握手"
    x_rw, x_rh = c.measure(x_t)
    c.add("x", "box", rx, 920, x_t, rw=x_rw, rh=x_rh, opt=3)
    c.down("aic", "x")

    # 汇合到写出
    out_t = "写出 rhat / 噪声缓存\n主核可 SkipRForward"
    out_rw, out_rh = c.measure(out_t)
    c.add("out", "box", cx, 1200, out_t, rw=out_rw, rh=out_rh, opt=1)
    # only → out
    c.poly(
        [
            (c.n["only"].cx, c.n["only"].bot()),
            (c.n["only"].cx, c.n["out"].cy),
            (c.n["out"].left(), c.n["out"].cy),
        ],
        (1, 0),
    )
    # x → out
    c.poly(
        [
            (c.n["x"].cx, c.n["x"].bot()),
            (c.n["x"].cx, c.n["out"].cy),
            (c.n["out"].right(), c.n["out"].cy),
        ],
        (-1, 0),
    )

    c.place_below("e", "oval", "out", "结束", cx=cx)
    c.down("out", "e")

    y = c.legend(
        [
            (1, "Host / 写回", "launch 与 rhat 缓存"),
            (2, "AIV CBD", "PRF + 位操作"),
            (3, "AIC Cube", "仅噪声正向 NTT"),
        ],
        c.n["e"].bot() + 48,
    )
    c.save(["fig-950-noise"], y)


def render_launch():
    """按算子分支选择 launch 序列（alg:950-flow）。"""
    c = R.roomy(2400, 3000, "950 Host：按算子选择 launch 序列（alg:950-flow）")
    cx = 700

    c.add("s", "oval", cx, 110, "开始")
    c.place_below("op", "dia", "s", "op 类型？", cx=cx)
    c.down("s", "op")

    # 三列：Decaps | KeyGen | Encaps
    col_d, col_k, col_e = 280, 900, 1550
    y0 = 380

    def col(prefix, x, title, steps, opt_main=2):
        c.add(f"{prefix}0", "box", x, y0, title, opt=1)
        prev = f"{prefix}0"
        for i, (text, opt) in enumerate(steps, 1):
            key = f"{prefix}{i}"
            c.place_below(key, "box", prev, text, cx=x, opt=opt, edge=80)
            c.down(prev, key)
            prev = key
        return prev

    last_d = col(
        "d",
        col_d,
        "Decaps",
        [
            ("Launch decrypt", 2),
            ("重 Encaps（复用积木）", 2),
            ("Launch select（FO）", 2),
        ],
    )
    last_k = col(
        "k",
        col_k,
        "KeyGen",
        [
            ("Launch matrix_batch\nSampleNTT Â", 2),
            ("Launch noise[+cube]\nCBD ± NTT", 3),
            ("Launch keygen_flow\nNTT/基乘/编码", 2),
        ],
    )
    last_e = col(
        "e",
        col_e,
        "Encaps",
        [
            ("Launch prepare/hash", 2),
            ("Launch encnoise[+cube]", 3),
            ("Launch encaps_main\n热路径积木", 2),
        ],
    )

    # 从菱形分三路
    c.poly(
        [
            (c.n["op"].left(), c.n["op"].cy),
            (col_d, c.n["op"].cy),
            (col_d, c.n["d0"].top()),
        ],
        (0, 1),
        lab="Decaps",
        lab_at=(col_d + 8, c.n["op"].cy - 28),
    )
    c.poly(
        [
            (c.n["op"].cx, c.n["op"].bot()),
            (c.n["op"].cx, c.n["op"].bot() + 36),
            (col_k, c.n["op"].bot() + 36),
            (col_k, c.n["k0"].top()),
        ],
        (0, 1),
        lab="KeyGen",
        lab_at=(c.n["op"].cx + 12, c.n["op"].bot() + 4),
    )
    c.poly(
        [
            (c.n["op"].right(), c.n["op"].cy),
            (col_e, c.n["op"].cy),
            (col_e, c.n["e0"].top()),
        ],
        (0, 1),
        lab="Encaps",
        lab_at=(c.n["op"].right() + 12, c.n["op"].cy - 28),
    )

    # 汇合 Synchronize
    bot = max(c.n[last_d].bot(), c.n[last_k].bot(), c.n[last_e].bot())
    syn_t = "Synchronize\n（各分支汇合）"
    _, syn_rh = c.measure(syn_t)
    c.add("syn", "box", cx, bot + EDGE + syn_rh, syn_t, opt=1)
    join_y = c.n["syn"].top() - 24
    for key in (last_d, last_k, last_e):
        n = c.n[key]
        c.d.line([(n.cx, n.bot()), (n.cx, join_y)], fill="#111", width=3)
    c.d.line([(c.n[last_d].cx, join_y), (c.n[last_e].cx, join_y)], fill="#111", width=3)
    c.d.line([(cx, join_y), (cx, c.n["syn"].top())], fill="#111", width=3)
    c.tip(cx, c.n["syn"].top(), 0, 1)

    c.place_below("end", "oval", "syn", "结束", cx=cx)
    c.down("syn", "end")

    y = c.legend(
        [
            (1, "Host 分支 / 同步", "按 op 选序列"),
            (2, "AIV 积木 launch", "matrix / flow / decrypt / select"),
            (3, "噪声 launch", "可带 Cube"),
        ],
        c.n["end"].bot() + 48,
    )
    c.save(["fig-950-launch"], y)


if __name__ == "__main__":
    render_opt_map()
    render_arch()
    render_batch()
    render_reg()
    render_ntt()
    render_noise()
    render_launch()
