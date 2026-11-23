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


def _xy(x, y):
    return int(round(x)), int(round(y))


def _v_line(c: R.C, x, y0, y1):
    x, y0, y1 = int(round(x)), int(round(y0)), int(round(y1))
    c.d.line([(x, y0), (x, y1)], fill="#111", width=3)


def _v_tip(c: R.C, x, y0, y1):
    """竖直箭头；线停在箭头前 3px，避免箭头处黑块叠线。"""
    x, y0, y1 = int(round(x)), int(round(y0)), int(round(y1))
    if y1 - y0 > 6:
        c.d.line([(x, y0), (x, y1 - 3)], fill="#111", width=3)
    c.tip(x, y1, 0, 1)


def _h_line(c: R.C, x0, x1, y):
    y = int(round(y))
    c.d.line([(int(round(x0)), y), (int(round(x1)), y)], fill="#111", width=3)


def _fan_down(c: R.C, x_spine, y_bot, fan_y, targets, labels):
    """菱形底 ↓ 到 fan_y，再左右横梁分叉，各列竖直落入框顶中心。

    中轴列：菱形底到框顶一条连续竖线（横梁从中轴左右伸出，不把中轴画成断箭）。
    标签放在 fan→框顶 长竖段落中段外侧，远离框顶角标。
    """
    x_spine, y_bot, fan_y = int(round(x_spine)), int(round(y_bot)), int(round(fan_y))
    xs = [int(round(x)) for x, _ in targets]
    left_xs = [x for x in xs if x < x_spine - 1]
    right_xs = [x for x in xs if x > x_spine + 1]
    mid = next(
        ((int(round(x)), box) for x, box in targets if abs(int(round(x)) - x_spine) < 2),
        None,
    )

    # 横梁：左右臂接到中轴
    if left_xs:
        _h_line(c, min(left_xs), x_spine, fan_y)
    if right_xs:
        _h_line(c, x_spine, max(right_xs), fan_y)
    if not left_xs and not right_xs and xs:
        _h_line(c, min(xs), max(xs), fan_y)

    # 中轴：一笔直下（有中轴目标）或只到横梁（无中轴目标）
    if mid is not None:
        _v_tip(c, x_spine, y_bot, int(round(mid[1].top())))
    else:
        _v_line(c, x_spine, y_bot, fan_y)

    # 左右列：从横梁竖直落入框顶
    for (x_col, box), lab in zip(targets, labels):
        x_col = int(round(x_col))
        y_top = int(round(box.top()))
        is_mid = abs(x_col - x_spine) < 2
        if not is_mid:
            _v_tip(c, x_col, fan_y, y_top)
        if not lab:
            continue
        tw, th = R.ts(c.d, lab, c.Flab)
        ly = int(round((fan_y + y_top) / 2 - th / 2))
        if is_mid:
            # 中轴标签再偏右，避免压竖线（KeyGen 曾被看成断箭）
            c.d.text((x_col + 28, ly), lab, fill="#C62828", font=c.Flab)
        elif x_col < x_spine:
            c.d.text((x_col - tw - 14, ly), lab, fill="#C62828", font=c.Flab)
        else:
            c.d.text((x_col + 14, ly), lab, fill="#C62828", font=c.Flab)


def render_noise():
    """适度竖向拉开：菱形→横梁→框顶够用即可，避免过长空白。"""
    c = R.roomy(1300, 3000, "950 噪声核：CBD 与可选 Cube 正向 NTT")
    cx = 560
    arm = 260
    lx, rx = cx - arm, cx + arm
    V = 120  # 适中：能躲开断箭/压字，又不至于整图过长

    c.add("s", "oval", cx, 100, "开始")
    c.place_below("h", "box", "s", "Host launch\nencnoise / noise_cube", cx=cx, opt=1, edge=V)
    c.down("s", "h")
    c.place_below("d", "dia", "h", "启用 Cube 噪声 NTT？\n（mode 2/4）", cx=cx, edge=V)
    c.down("h", "d")

    # 菱形底 → 横梁 → 再留一段空白到框顶（约 1.5×V）
    fan_y = int(c.n["d"].bot() + V + 20)
    only_t = "仅 AIV：PRF → CBD\n噪声留在系数域"
    aiv_t = "AIV：SoA Keccak PRF\nCBD / PackTile（RegTensor）"
    only_rw, only_rh = c.measure(only_t)
    aiv_rw, aiv_rh = c.measure(aiv_t)
    top1 = fan_y + V + 40
    c.add("only", "box", lx, top1 + only_rh, only_t, rw=only_rw, rh=only_rh, opt=2)
    c.add("aiv", "box", rx, top1 + aiv_rh, aiv_t, rw=aiv_rw, rh=aiv_rh, opt=2)

    _fan_down(
        c,
        c.n["d"].cx,
        c.n["d"].bot(),
        fan_y,
        [(lx, c.n["only"]), (rx, c.n["aiv"])],
        ["否", "是"],
    )

    c.place_below(
        "aic", "box", "aiv", "AIC：LoadData\nMmad(m×64×128)\nFixpipe → UB", cx=rx, opt=3, edge=V
    )
    c.down("aiv", "aic")
    c.place_below(
        "x", "box", "aic", "CrossCore 同步\nPack 与 CubeTile 握手", cx=rx, opt=3, edge=V
    )
    c.down("aic", "x")

    out_t = "写出 rhat / 噪声缓存；主核可 SkipRForward"
    out_left = min(c.n["only"].left(), c.n["x"].left()) - 12
    out_right = max(c.n["only"].right(), c.n["x"].right()) + 12
    out_cx = (out_left + out_right) / 2
    out_rw = (out_right - out_left) / 2
    _, out_rh = c.measure(out_t)
    out_rh = max(out_rh, 28)
    out_top = c.n["x"].bot() + V
    c.add("out", "box", out_cx, out_top + out_rh, out_t, rw=out_rw, rh=out_rh, opt=1)

    _v_tip(c, c.n["only"].cx, c.n["only"].bot(), c.n["out"].top())
    _v_tip(c, c.n["x"].cx, c.n["x"].bot(), c.n["out"].top())

    c.place_below("e", "oval", "out", "结束", cx=out_cx, edge=V)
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
    """适度竖向拉开：KeyGen 中轴一笔直下；行对齐；空白适中。"""
    c = R.roomy(1600, 3200, "950 Host：按算子选择 launch 序列（alg:950-flow）")
    cx = 720
    span = 380
    col_d, col_k, col_e = cx - span, cx, cx + span
    V = 120

    c.add("s", "oval", cx, 100, "开始")
    c.place_below("op", "dia", "s", "op 类型？", cx=cx, edge=V)
    c.down("s", "op")

    # 菱形底 → 横梁 → 再留适中空白到框顶（够躲开断箭/压字即可）
    fan_y = int(c.n["op"].bot() + V + 20)
    hdr_top = fan_y + V + 40

    rows = [
        [("d0", col_d, "Decaps", 1), ("k0", col_k, "KeyGen", 1), ("e0", col_e, "Encaps", 1)],
        [
            ("d1", col_d, "Launch decrypt", 2),
            ("k1", col_k, "Launch matrix_batch\nSampleNTT(A)", 2),
            ("e1", col_e, "Launch prepare/hash", 2),
        ],
        [
            ("d2", col_d, "重 Encaps（复用积木）", 2),
            ("k2", col_k, "Launch noise[+cube]\nCBD ± NTT", 3),
            ("e2", col_e, "Launch encnoise[+cube]", 3),
        ],
        [
            ("d3", col_d, "Launch select（FO）", 2),
            ("k3", col_k, "Launch keygen_flow\nNTT/基乘/编码", 2),
            ("e3", col_e, "Launch encaps_main\n热路径积木", 2),
        ],
    ]
    y_cursor = hdr_top
    row_keys = []
    for row in rows:
        measured = [(key, x, text, opt, *c.measure(text)) for key, x, text, opt in row]
        max_rh = max(rh for *_, rh in measured)
        cy = y_cursor + max_rh
        keys = []
        for key, x, text, opt, rw, rh in measured:
            c.add(key, "box", x, cy, text, rw=rw, rh=rh, opt=opt)
            keys.append(key)
        row_keys.append(keys)
        y_cursor = cy + max_rh + V
    for col in zip(*row_keys):
        for a, b in zip(col, col[1:]):
            c.down(a, b)
    last_d, last_k, last_e = row_keys[-1]

    assert abs(c.n["op"].cx - c.n["k0"].cx) < 1.0, (c.n["op"].cx, c.n["k0"].cx)
    # 横梁到 KeyGen 顶至少 V（适中竖线，避免再贴死）
    assert c.n["k0"].top() - fan_y >= V, (c.n["k0"].top(), fan_y, V)

    _fan_down(
        c,
        c.n["op"].cx,
        c.n["op"].bot(),
        fan_y,
        [(col_d, c.n["d0"]), (col_k, c.n["k0"]), (col_e, c.n["e0"])],
        ["Decaps", "KeyGen", "Encaps"],
    )

    bot = max(c.n[last_d].bot(), c.n[last_k].bot(), c.n[last_e].bot())
    syn_t = "Synchronize（各分支汇合）"
    syn_left = min(c.n[last_d].left(), c.n[last_k].left(), c.n[last_e].left()) - 10
    syn_right = max(c.n[last_d].right(), c.n[last_k].right(), c.n[last_e].right()) + 10
    syn_cx = (syn_left + syn_right) / 2
    syn_rw = (syn_right - syn_left) / 2
    _, syn_rh = c.measure(syn_t)
    syn_rh = max(syn_rh, 26)
    c.add("syn", "box", syn_cx, bot + V + syn_rh, syn_t, rw=syn_rw, rh=syn_rh, opt=1)
    for key in (last_d, last_k, last_e):
        n = c.n[key]
        _v_tip(c, n.cx, n.bot(), c.n["syn"].top())

    c.place_below("end", "oval", "syn", "结束", cx=syn_cx, edge=V)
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
