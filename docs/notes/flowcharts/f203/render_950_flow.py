#!/usr/bin/env python3
"""950 基本流程图：对齐 910 O2 的间距与连线习惯（不挤、不绕大圈）。"""
from __future__ import annotations

import render_opt_flow as R

EDGE = R.EDGE


def save_tight(c: R.C, names, bottom: float, pad: int = 60):
    right = min(c.W, max((n.right() for n in c.n.values()), default=c.W - 1) + pad)
    right = max(int(right), 700)
    bot = min(c.H, int(bottom))
    im2 = c.im.crop((0, 0, right, bot))
    R.ART.mkdir(parents=True, exist_ok=True)
    for name in names:
        im2.save(R.OUT / f"{name}.png")
        im2.convert("RGB").save(R.OUT / f"{name}.pdf", "PDF", resolution=160)
        try:
            im2.save(R.ART / f"{name}.png")
        except OSError:
            pass
        print("wrote", name, f"({im2.size[0]}x{im2.size[1]})")


def render_opt_map():
    # 与 O2 同级的中轴/右栏/左轨间距
    c = R.roomy(1700, 3600, "950 Encaps 主路径总览（对应正文 O1–O9）")
    cx, lx, rail = 480, 1120, 100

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
            ("m", "û ← Σ_j Basemul(A[p,j], ŷ[j])\n（basemul / matrix_dot）", 2),
            ("c1", "u,v ← InttVf；Compress/Encode\n（codec_vf）", 2),
            ("w", "写出 c‖K 到请求 r 的 GM 条带", 1),
        ],
        lx=lx,
        rail=rail,
        back_lab="下一请求 r",
    )
    last = c.n[keys[-1]]
    syn_t = "Synchronize\nHost 取回结果"
    _, syn_rh = c.measure(syn_t)
    c.add("sync", "box", cx, last.bot() + EDGE + 52 + syn_rh, syn_t, opt=1)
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
    save_tight(c, ["fig-950-opt-map"], y)


def render_arch():
    c = R.roomy(1100, 2100, "950 调用链：Host 编排到设备核")
    cx = 480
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
    save_tight(c, ["fig-950-arch"], y)


def render_batch():
    c = R.roomy(1700, 3000, "950 independent_batch 分核（alg:950-batch）")
    cx, lx, rail = 520, 1180, 100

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
    c.place_below("d0", "dia", "bid", "bid ≥ B ?", cx=cx)
    c.down("bid", "d0")

    # 早退直接画成终点椭圆，避免 return→底部长竖线
    ret_t = "结束"
    ret_rw, ret_rh = c.measure(ret_t, "oval")
    ret_cx = c.n["d0"].left() - 90 - ret_rw
    c.add("ret", "oval", ret_cx, c.n["d0"].cy, ret_t, rw=ret_rw, rh=ret_rh)
    c.poly(
        [(c.n["d0"].left(), c.n["d0"].cy), (c.n["ret"].right(), c.n["ret"].cy)],
        (-1, 0),
        lab="是",
        lab_at=(c.n["ret"].right() + 8, c.n["d0"].cy - 28),
    )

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
    c.add("e", "oval", cx, last.bot() + EDGE + 52 + 36, "结束")
    R.no_down(c, "dt", "e")

    y = c.legend(
        [
            (1, "分核 / tiling", "bid 与 tile 决定本核请求子集"),
            (2, "单请求处理", "见热路径 / NTT 等图"),
        ],
        c.n["e"].bot() + 48,
    )
    save_tight(c, ["fig-950-batch"], y)


def render_reg():
    c = R.roomy(1700, 3200, "950 单请求热路径 ProcessOneRequest（Encaps）")
    cx, lx, rail = 500, 1180, 100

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
            ("bm", "acc ← Σ_j BasemulVf(A[p,j], ŷ[j])\nMont + ζ（RegTensor）", 2),
            ("pi", "p ← p + 1", 0),
        ],
        lx=lx,
        rail=rail,
        back_lab="下一 p",
    )
    last = c.n[keys[-1]]
    iv_t = "InttVf(û)；+e1 得 u\nv 路径同构"
    _, iv_rh = c.measure(iv_t)
    c.add("iv", "box", cx, last.bot() + EDGE + 52 + iv_rh, iv_t, opt=2)
    R.no_down(c, "dp", "iv")
    c.place_below("co", "box", "iv", "Compress / Encode（codec_vf）\n拼 c", cx=cx, opt=2)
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
    save_tight(c, ["fig-950-reg"], y)


def render_ntt():
    c = R.roomy(1700, 3200, "950 NTT：MlKemNttVF 寄存器蝶形（alg:950-ntt）")
    cx, lx, rail = 500, 1180, 100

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
    out_t = "输出：canonical poly[256]"
    _, out_rh = c.measure(out_t)
    c.add("out", "box", cx, last.bot() + EDGE + 52 + out_rh, out_t, opt=2)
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
    save_tight(c, ["fig-950-ntt"], y)


def render_noise():
    c = R.roomy(1400, 2300, "950 噪声核：CBD 与可选 Cube 正向 NTT")
    cx = 580
    lx, rx = 280, 880

    c.add("s", "oval", cx, 100, "开始")
    c.place_below("h", "box", "s", "Host launch\nencnoise / noise_cube", cx=cx, opt=1)
    c.down("s", "h")
    c.place_below("d", "dia", "h", "启用 Cube 噪声 NTT？\n（mode 2/4）", cx=cx)
    c.down("h", "d")

    # 右栏先铺满，再把左栏「仅 AIV」贴到右栏底附近，避免左侧长空竖线
    y1 = c.n["d"].bot() + EDGE + 20
    aiv_t = "AIV：SoA Keccak PRF\nCBD / PackTile（RegTensor）"
    aiv_rw, aiv_rh = c.measure(aiv_t)
    c.add("aiv", "box", rx, y1 + aiv_rh, aiv_t, rw=aiv_rw, rh=aiv_rh, opt=2)
    c.place_below("aic", "box", "aiv", "AIC：LoadData\nMmad(m×64×128)\nFixpipe → UB", cx=rx, opt=3)
    c.down("aiv", "aic")
    c.place_below("x", "box", "aic", "CrossCore 同步\nPack 与 CubeTile 握手", cx=rx, opt=3)
    c.down("aic", "x")

    only_t = "仅 AIV：PRF → CBD\n噪声留在系数域"
    only_rw, only_rh = c.measure(only_t)
    # 与 CrossCore 框中线对齐，左右汇合臂等长
    c.add("only", "box", lx, c.n["x"].cy, only_t, rw=only_rw, rh=only_rh, opt=2)

    c.poly(
        [
            (c.n["d"].right(), c.n["d"].cy),
            (rx, c.n["d"].cy),
            (rx, c.n["aiv"].top()),
        ],
        (0, 1),
        lab="是",
        lab_at=(c.n["d"].right() + 12, c.n["d"].cy - 28),
    )
    c.poly(
        [
            (c.n["d"].left(), c.n["d"].cy),
            (lx, c.n["d"].cy),
            (lx, c.n["only"].top()),
        ],
        (0, 1),
        lab="否",
        lab_at=((c.n["d"].left() + lx) / 2 - 12, c.n["d"].cy - 28),
    )

    join_y = max(c.n["only"].bot(), c.n["x"].bot()) + 44
    out_t = "写出 rhat / 噪声缓存\n主核可 SkipRForward"
    _, out_rh = c.measure(out_t)
    c.add("out", "box", cx, join_y + 36 + out_rh, out_t, opt=1)

    for key in ("only", "x"):
        n = c.n[key]
        c.d.line([(n.cx, n.bot()), (n.cx, join_y)], fill="#111", width=3)
    c.d.line([(c.n["only"].cx, join_y), (c.n["x"].cx, join_y)], fill="#111", width=3)
    c.d.line([(cx, join_y), (cx, c.n["out"].top())], fill="#111", width=3)
    c.tip(cx, c.n["out"].top(), 0, 1)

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
    save_tight(c, ["fig-950-noise"], y)


def render_launch():
    c = R.roomy(1500, 2300, "950 Host：按算子选择 launch 序列（alg:950-flow）")
    cx = 700
    span = 400
    col_d, col_k, col_e = cx - span, cx, cx + span

    c.add("s", "oval", cx, 100, "开始")
    c.place_below("op", "dia", "s", "op 类型？", cx=cx)
    c.down("s", "op")

    y0 = c.n["op"].bot() + 90

    def fill_col(prefix, x, title, steps):
        c.add(f"{prefix}0", "box", x, y0, title, opt=1)
        prev = f"{prefix}0"
        for i, (text, opt) in enumerate(steps, 1):
            key = f"{prefix}{i}"
            c.place_below(key, "box", prev, text, cx=x, opt=opt, edge=80)
            c.down(prev, key)
            prev = key
        return prev

    last_d = fill_col(
        "d",
        col_d,
        "Decaps",
        [
            ("Launch decrypt", 2),
            ("重 Encaps（复用积木）", 2),
            ("Launch select（FO）", 2),
        ],
    )
    last_k = fill_col(
        "k",
        col_k,
        "KeyGen",
        [
            ("Launch matrix_batch\nSampleNTT(A)", 2),
            ("Launch noise[+cube]\nCBD ± NTT", 3),
            ("Launch keygen_flow\nNTT/基乘/编码", 2),
        ],
    )
    last_e = fill_col(
        "e",
        col_e,
        "Encaps",
        [
            ("Launch prepare/hash", 2),
            ("Launch encnoise[+cube]", 3),
            ("Launch encaps_main\n热路径积木", 2),
        ],
    )

    fan_y = min(c.n["d0"].top(), c.n["k0"].top(), c.n["e0"].top()) - 32
    c.d.line([(c.n["op"].cx, c.n["op"].bot()), (c.n["op"].cx, fan_y)], fill="#111", width=3)
    c.d.line([(col_d, fan_y), (col_e, fan_y)], fill="#111", width=3)
    for x, key, lab in ((col_d, "d0", "Decaps"), (col_k, "k0", "KeyGen"), (col_e, "e0", "Encaps")):
        top = c.n[key].top()
        c.d.line([(x, fan_y), (x, top)], fill="#111", width=3)
        c.tip(x, top, 0, 1)
        tw, _ = R.ts(c.d, lab, c.Flab)
        c.d.text((x - tw / 2, fan_y - 26), lab, fill="#C62828", font=c.Flab)

    bot = max(c.n[last_d].bot(), c.n[last_k].bot(), c.n[last_e].bot())
    join_y = bot + 36
    syn_t = "Synchronize\n（各分支汇合）"
    _, syn_rh = c.measure(syn_t)
    c.add("syn", "box", cx, join_y + 32 + syn_rh, syn_t, opt=1)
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
    save_tight(c, ["fig-950-launch"], y)


if __name__ == "__main__":
    render_opt_map()
    render_arch()
    render_batch()
    render_reg()
    render_ntt()
    render_noise()
    render_launch()
