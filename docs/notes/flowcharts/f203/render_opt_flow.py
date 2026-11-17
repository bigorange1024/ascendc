#!/usr/bin/env python3
"""910B3 opt flowcharts — O2 layout grammar:
- diamond ON the center spine
- loop body = RIGHT column; names/vars match TeX algorithms (alg:910-*)
- left-rail back-edge
"""
from __future__ import annotations

from dataclasses import dataclass
from pathlib import Path
from typing import Dict, Iterable, List, Sequence, Tuple

from PIL import Image, ImageDraw, ImageFont

OUT = Path(__file__).resolve().parent
ART = Path("/opt/cursor/artifacts")
OPT = {
    1: ("#FFF8E1", "#F9A825"),
    2: ("#E8F5E9", "#2E7D32"),
    3: ("#E3F2FD", "#1565C0"),
}


def font(sz: int):
    try:
        return ImageFont.truetype("/usr/share/fonts/truetype/wqy/wqy-microhei.ttc", sz)
    except Exception:
        return ImageFont.load_default()


FB, FS, FN, FMARK = font(20), font(16), font(14), font(17)


def ts(d, t, f):
    b = d.textbbox((0, 0), t, font=f)
    return b[2] - b[0], b[3] - b[1]


@dataclass
class Node:
    kind: str
    cx: float
    cy: float
    rw: float
    rh: float
    text: str
    opt: int = 0

    def top(self):
        return self.cy - self.rh

    def bot(self):
        return self.cy + self.rh

    def left(self):
        return self.cx - self.rw

    def right(self):
        return self.cx + self.rw


class C:
    def __init__(self, w, h, title, *, body_font=None, label_font=None, oval_font=None, note_font=None):
        self.W, self.H = w, h
        self.Fbody = body_font or FS
        self.Flab = label_font or FS
        self.Foval = oval_font or FB
        self.Fnote = note_font or FN
        self.im = Image.new("RGB", (w, h), "#FFFFFF")
        self.d = ImageDraw.Draw(self.im)
        self.d.rectangle([0, 0, w, 52], fill="#1565C0")
        self.d.text((16, 12), title, fill="#FFF", font=FB)
        self.n: Dict[str, Node] = {}

    def ctext(self, cx, cy, text, f, fill="#000"):
        lines = text.split("\n")
        sizes = [ts(self.d, line, f) for line in lines]
        gap = 3
        th = sum(h for _, h in sizes) + max(0, len(lines) - 1) * gap
        y = cy - th / 2
        for line, (w, h) in zip(lines, sizes):
            self.d.text((cx - w / 2, y), line, fill=fill, font=f)
            y += h + gap

    def measure(self, text, kind="box"):
        """Snug box size from body-font metrics (large text, little empty pad)."""
        lines = text.split("\n")
        tw = max(ts(self.d, ln, self.Fbody)[0] for ln in lines)
        ascent, descent = self.Fbody.getmetrics()
        line_h = ascent + descent
        th = line_h * len(lines) + max(0, len(lines) - 1) * 2
        if kind == "oval":
            return 74, 36
        if kind == "dia":
            return max(118, tw // 2 + 34), max(46, th // 2 + 22)
        return max(108, tw // 2 + 16), max(24, th // 2 + 8)

    def add(self, key, kind, cx, cy, text, rw=None, rh=None, opt=0):
        if rw is None or rh is None:
            arw, arh = self.measure(text, kind)
            rw = rw if rw is not None else arw
            rh = rh if rh is not None else arh
        node = Node(kind, cx, cy, rw, rh, text, opt)
        self.n[key] = node
        self._draw(node)
        return node

    def below(self, prev_key: str, rh: float, edge: float = 100) -> float:
        return self.n[prev_key].bot() + edge + rh

    def place_below(self, key, kind, prev_key, text, *, cx, opt=0, edge=100, rw=None, rh=None):
        if rw is None or rh is None:
            arw, arh = self.measure(text, kind)
            rw = rw if rw is not None else arw
            rh = rh if rh is not None else arh
        return self.add(key, kind, cx, self.below(prev_key, rh, edge), text, rw=rw, rh=rh, opt=opt)

    def _draw(self, n: Node):
        if n.kind == "oval":
            self.d.ellipse([n.left(), n.top(), n.right(), n.bot()], fill="#F5F5F5", outline="#000", width=3)
            self.ctext(n.cx, n.cy, n.text, self.Foval)
        elif n.kind == "dia":
            pts = [(n.cx, n.top()), (n.right(), n.cy), (n.cx, n.bot()), (n.left(), n.cy)]
            self.d.polygon(pts, fill="#FFFDE7", outline="#000")
            self.d.line(pts + [pts[0]], fill="#000", width=3)
            self.ctext(n.cx, n.cy, n.text, self.Fbody)
        else:
            fill, stroke, w = ("#FFF", "#000", 2)
            if n.opt:
                fill, stroke = OPT[n.opt]
                w = 4
            self.d.rectangle([n.left(), n.top(), n.right(), n.bot()], fill=fill, outline=stroke, width=w)
            self.ctext(n.cx, n.cy, n.text, self.Fbody)
            if n.opt:
                # keep badge outside the box corner so borders stay clean
                bx, by = n.left() - 34, n.top() - 14
                self.d.ellipse([bx, by, bx + 24, by + 24], fill=OPT[n.opt][1])
                mw, _ = ts(self.d, str(n.opt), FMARK)
                self.d.text((bx + 12 - mw / 2, by + 2), str(n.opt), fill="#FFF", font=FMARK)

    def tip(self, x, y, dx, dy):
        L = (dx * dx + dy * dy) ** 0.5 or 1
        ux, uy = dx / L, dy / L
        px, py = -uy, ux
        self.d.polygon(
            [(x, y), (x - 10 * ux + 5 * px, y - 10 * uy + 5 * py), (x - 10 * ux - 5 * px, y - 10 * uy - 5 * py)],
            fill="#111",
        )

    def down(self, a, b, lab=None):
        a, b = self.n[a], self.n[b]
        self.d.line([(a.cx, a.bot()), (a.cx, b.top())], fill="#111", width=3)
        self.tip(a.cx, b.top(), 0, 1)
        if lab:
            self.d.text((a.cx + 8, (a.bot() + b.top()) / 2 - 8), lab, fill="#C62828", font=self.Flab)

    def right(self, a, b, lab=None):
        a, b = self.n[a], self.n[b]
        y = a.cy
        self.d.line([(a.right(), y), (b.left(), y)], fill="#111", width=3)
        self.tip(b.left(), y, 1, 0)
        if lab:
            w, _ = ts(self.d, lab, self.Flab)
            self.d.text(((a.right() + b.left()) / 2 - w / 2, y - 20), lab, fill="#C62828", font=self.Flab)

    def poly(self, pts, tip_dir, lab=None, lab_at=None, color="#111"):
        for p, q in zip(pts, pts[1:]):
            self.d.line([p, q], fill=color, width=3)
        self.tip(pts[-1][0], pts[-1][1], tip_dir[0], tip_dir[1])
        if lab:
            x, y = lab_at or pts[len(pts) // 2]
            self.d.text((x, y), lab, fill="#C62828", font=self.Flab)

    def chain(self, *keys):
        for a, b in zip(keys, keys[1:]):
            self.down(a, b)

    def loop_right(
        self,
        dia_key: str,
        body: Sequence[Tuple[str, str, int]],
        *,
        lx: float,
        rail: float,
        back_lab: str,
        yes_lab: str = "是",
        edge: float = 100,
        back_drop: float = 52,
    ) -> List[str]:
        """YES from diamond → right column (edge gaps) → left-rail back to diamond."""
        dia = self.n[dia_key]
        keys: List[str] = []
        prev_bot = None
        for i, (k, text, opt) in enumerate(body):
            rw, rh = self.measure(text, "box")
            cy = dia.cy if i == 0 else prev_bot + edge + rh
            self.add(k, "box", lx, cy, text, rw=rw, rh=rh, opt=opt)
            keys.append(k)
            prev_bot = self.n[k].bot()
        first = self.n[keys[0]]
        mid = (dia.right() + first.left()) / 2
        self.poly(
            [(dia.right(), dia.cy), (mid, dia.cy), (mid, first.cy), (first.left(), first.cy)],
            (1, 0),
            lab=yes_lab,
            lab_at=(dia.right() + 18, dia.cy - 28),
        )
        for a, b in zip(keys, keys[1:]):
            self.down(a, b)
        last = self.n[keys[-1]]
        self.poly(
            [
                (last.cx, last.bot()),
                (last.cx, last.bot() + back_drop),
                (rail, last.bot() + back_drop),
                (rail, dia.cy),
                (dia.left(), dia.cy),
            ],
            (1, 0),
            lab=back_lab,
            lab_at=(rail + 10, last.bot() + 10),
            color="#1565C0",
        )
        return keys

    def legend(self, rows, y0):
        h = 44 + 38 * len(rows) + 28
        self.d.rectangle([36, y0, self.W - 36, y0 + h], outline="#90A4AE", width=2)
        self.d.text(
            (50, y0 + 10),
            "落点编号=读图先后；节点=AscendC/ACL 操作；菱形+蓝回边=真实循环（非串行算法函数链）",
            fill="#000",
            font=self.Fnote,
        )
        y = y0 + 42
        for opt, title, detail in rows:
            fill, stroke = OPT[opt]
            self.d.rectangle([50, y, 86, y + 24], fill=fill, outline=stroke, width=3)
            self.d.ellipse([96, y, 120, y + 24], fill=stroke)
            mw, _ = ts(self.d, str(opt), FMARK)
            self.d.text((108 - mw / 2, y + 2), str(opt), fill="#FFF", font=FMARK)
            self.d.text((132, y + 2), f"{title} — {detail}", fill="#212121", font=self.Fnote)
            y += 36
        return y0 + h + 12

    def save(self, names: Iterable[str], bottom: float):
        im2 = self.im.crop((0, 0, self.W, min(self.H, int(bottom))))
        ART.mkdir(parents=True, exist_ok=True)
        for name in names:
            im2.save(OUT / f"{name}.png")
            im2.convert("RGB").save(OUT / f"{name}.pdf", "PDF", resolution=160)
            im2.save(ART / f"{name}.png")
            print("wrote", name)


EDGE = 100


# ---------------------------------------------------------------------------
# O2 — FwdNtt; names/control match alg:910-aiv-ntt
# ---------------------------------------------------------------------------
def render_o2():
    c = roomy(2400, 4200, "O2：FwdNtt（与 alg:910-aiv-ntt 同名同序）")
    cx, lx, lx2, rail = 520, 1280, 1880, 100

    c.add("s", "oval", cx, 120, "开始")
    c.place_below(
        "in",
        "box",
        "s",
        "UB：data[256]、spare[256]\n"
        "绑定 rt[7·128]、map[7·256]",
        cx=cx,
    )
    c.down("s", "in")
    c.place_below("us0", "box", "in", "useSpare ← 0\nstage ← 0", cx=cx, opt=1)
    c.down("in", "us0")
    c.place_below("sd", "dia", "us0", "stage ≤ 6 ?", cx=cx)
    c.down("us0", "sd")

    # YES → stage = 0?
    s0_rw, s0_rh = c.measure("stage = 0 ?", "dia")
    c.add("s0", "dia", lx, c.n["sd"].cy, "stage = 0 ?", rw=s0_rw, rh=s0_rh)
    mid = (c.n["sd"].right() + c.n["s0"].left()) / 2
    c.poly(
        [
            (c.n["sd"].right(), c.n["sd"].cy),
            (mid, c.n["sd"].cy),
            (mid, c.n["s0"].cy),
            (c.n["s0"].left(), c.n["s0"].cy),
        ],
        (1, 0),
        lab="是",
        lab_at=(c.n["sd"].right() + 14, c.n["sd"].cy - 28),
    )

    # stage=0 YES → Butterfly on data
    bf0_t = "Butterfly(data, data[128], rt, 0)\n（半长 128；Mul/Muls/Shift/Add/Sub）"
    bf0_rw, bf0_rh = c.measure(bf0_t)
    c.add("bf0", "box", lx2, c.n["s0"].cy, bf0_t, rw=bf0_rw, rh=bf0_rh, opt=2)
    c.right("s0", "bf0", lab="是")

    # stage=0 NO → useSpare branch
    us_rw, us_rh = c.measure("useSpare = 0 ?", "dia")
    cy_us = max(c.n["s0"].bot(), c.n["bf0"].bot()) + EDGE + us_rh
    c.add("usd", "dia", lx, cy_us, "useSpare = 0 ?", rw=us_rw, rh=us_rh, opt=1)
    no_down(c, "s0", "usd")

    # useSpare=0 → src=data dst=spare; else src=spare dst=data
    sel0_t = "src ← data；dst ← spare"
    sel0_rw, sel0_rh = c.measure(sel0_t)
    c.add("sel0", "box", lx2, c.n["usd"].cy, sel0_t, rw=sel0_rw, rh=sel0_rh, opt=1)
    c.right("usd", "sel0", lab="是")

    sel1_t = "src ← spare；dst ← data"
    sel1_rw, sel1_rh = c.measure(sel1_t)
    cy_sel1 = c.n["usd"].bot() + EDGE + sel1_rh
    c.add("sel1", "box", lx, cy_sel1, sel1_t, rw=sel1_rw, rh=sel1_rh, opt=1)
    no_down(c, "usd", "sel1")

    # join → Gather + Butterfly + flip
    join_y = max(c.n["sel0"].bot(), c.n["sel1"].bot()) + 40
    c.d.line([(c.n["sel0"].cx, c.n["sel0"].bot()), (c.n["sel0"].cx, join_y)], fill="#111", width=3)
    c.d.line([(c.n["sel1"].cx, c.n["sel1"].bot()), (c.n["sel1"].cx, join_y)], fill="#111", width=3)
    c.d.line([(c.n["sel1"].cx, join_y), (c.n["sel0"].cx, join_y)], fill="#111", width=3)

    gath_t = "Gather(dst ← src,\nmap[(stage−1)·256], 0, 256)"
    gath_rw, gath_rh = c.measure(gath_t)
    cy_gath = join_y + EDGE + gath_rh
    c.add("gath", "box", lx, cy_gath, gath_t, rw=gath_rw, rh=gath_rh, opt=3)
    c.poly([(lx, join_y), (lx, c.n["gath"].top())], (0, 1))

    bf_t = "Butterfly(dst, dst[128], rt, stage)\n（半长 128；同左微操作串）"
    bf_rw, bf_rh = c.measure(bf_t)
    c.add("bf", "box", lx, c.n["gath"].bot() + EDGE + bf_rh, bf_t, rw=bf_rw, rh=bf_rh, opt=2)
    c.down("gath", "bf")

    flip_t = "useSpare ← 1 − useSpare"
    flip_rw, flip_rh = c.measure(flip_t)
    c.add("flip", "box", lx, c.n["bf"].bot() + EDGE + flip_rh, flip_t, rw=flip_rw, rh=flip_rh, opt=1)
    c.down("bf", "flip")

    # merge stage=0 path (bf0) into stage++ 
    sinc_t = "stage ← stage + 1"
    sinc_rw, sinc_rh = c.measure(sinc_t)
    cy_sinc = max(c.n["flip"].bot(), c.n["bf0"].bot()) + EDGE + sinc_rh
    c.add("sinc", "box", lx, cy_sinc, sinc_t, rw=sinc_rw, rh=sinc_rh)
    c.down("flip", "sinc")
    # bf0 drops down to sinc
    mid_bf = (c.n["bf0"].bot() + c.n["sinc"].cy) / 2
    c.poly(
        [
            (c.n["bf0"].cx, c.n["bf0"].bot()),
            (c.n["bf0"].cx, mid_bf),
            (c.n["sinc"].cx, mid_bf),
            (c.n["sinc"].cx, c.n["sinc"].top()),
        ],
        (0, 1),
    )

    # back-edge to stage ≤ 6?
    c.poly(
        [
            (c.n["sinc"].cx, c.n["sinc"].bot()),
            (c.n["sinc"].cx, c.n["sinc"].bot() + 52),
            (rail, c.n["sinc"].bot() + 52),
            (rail, c.n["sd"].cy),
            (c.n["sd"].left(), c.n["sd"].cy),
        ],
        (1, 0),
        lab="下一 stage",
        lab_at=(rail + 10, c.n["sinc"].bot() + 10),
        color="#1565C0",
    )

    # after loop: final Gather bit-rev
    fin_sel_t = "若 useSpare=0：src←data；dst←spare\n" "否则：src←spare；dst←data"
    fin_sel_rw, fin_sel_rh = c.measure(fin_sel_t)
    cy_fin = max(c.n["sinc"].bot(), c.n["sd"].bot()) + EDGE + 52 + fin_sel_rh
    c.add("finsel", "box", cx, cy_fin, fin_sel_t, rw=fin_sel_rw, rh=fin_sel_rh, opt=1)
    no_down(c, "sd", "finsel")

    c.place_below(
        "fing",
        "box",
        "finsel",
        "Gather(dst ← src, map[6·256], 0, 256)\n（末次 bit-rev 偶奇对序）",
        cx=cx,
        opt=3,
    )
    c.down("finsel", "fing")
    c.place_below("finus", "box", "fing", "useSpare ← 1 − useSpare", cx=cx, opt=1)
    c.down("fing", "finus")
    c.place_below(
        "cur",
        "box",
        "finus",
        "若 useSpare=0：cur ← data\n否则：cur ← spare",
        cx=cx,
        opt=1,
    )
    c.down("finus", "cur")
    c.place_below("bar", "box", "cur", "BarrettCanonical(cur)", cx=cx)
    c.down("cur", "bar")
    c.place_below("spd", "dia", "bar", "useSpare = 1 ?", cx=cx)
    c.down("bar", "spd")

    dc_t = "DataCopy(data ← spare, 256)"
    dc_rw, dc_rh = c.measure(dc_t)
    c.add("dc", "box", lx, c.n["spd"].cy, dc_t, rw=dc_rw, rh=dc_rh)
    c.poly(
        [
            (c.n["spd"].right(), c.n["spd"].cy),
            (c.n["dc"].left(), c.n["spd"].cy),
        ],
        (1, 0),
        lab="是",
        lab_at=(c.n["spd"].right() + 14, c.n["spd"].cy - 28),
    )

    ret_t = "return data"
    ret_rw, ret_rh = c.measure(ret_t)
    cy_ret = max(c.n["spd"].bot(), c.n["dc"].bot()) + EDGE + ret_rh
    c.add("ret", "box", cx, cy_ret, ret_t, rw=ret_rw, rh=ret_rh)
    no_down(c, "spd", "ret")
    # dc → ret
    c.poly(
        [
            (c.n["dc"].cx, c.n["dc"].bot()),
            (c.n["dc"].cx, c.n["ret"].cy),
            (c.n["ret"].right(), c.n["ret"].cy),
        ],
        (-1, 0),
    )

    c.place_below("e", "oval", "ret", "结束", cx=cx)
    c.down("ret", "e")
    y = c.legend(
        [
            (1, "data/spare 双工作区", "useSpare 选 src/dst 并层间翻转"),
            (2, "半长 128 Butterfly", "向量 Mul/Muls/Shift/Add/Sub；一框表示微操作串"),
            (3, "Gather 调度", "层间 map[(stage−1)·256]；末次 map[6·256] bit-rev"),
        ],
        c.n["e"].bot() + 48,
    )
    c.save(["fig-910-o2-ntt"], y)


def roomy(w: int, h: int, title: str) -> C:
    """Shared style with O3: large body font + snug boxes + wide canvas."""
    return C(
        w,
        h,
        title,
        body_font=font(26),
        label_font=font(20),
        oval_font=font(26),
        note_font=font(16),
    )


def no_down(c: C, dia_key: str, next_key: str, lab: str = "否"):
    c.poly(
        [(c.n[dia_key].cx, c.n[dia_key].bot()), (c.n[dia_key].cx, c.n[next_key].top())],
        (0, 1),
        lab=lab,
        lab_at=(c.n[dia_key].cx + 16, c.n[dia_key].bot() + 24),
    )


def spine_after_loop(c: C, loop_keys: Sequence[str], dia_key: str, key: str, text: str, *, cx: float, opt: int = 0):
    """Place next spine node below both the loop body and the diamond."""
    rw, rh = c.measure(text, "box")
    cy = max(c.n[loop_keys[-1]].bot(), c.n[dia_key].bot()) + EDGE + rh
    return c.add(key, "box", cx, cy, text, rw=rw, rh=rh, opt=opt)


# ---------------------------------------------------------------------------
# O3 — roomy gaps; compact boxes with larger body font
# ---------------------------------------------------------------------------
def render_o3():
    c = roomy(2300, 3200, "O3：AscendC 操作流（同色串行合并；分支仍用菱形）")
    cx, lx, rail, lx2 = 540, 1380, 100, 1880

    c.add("s", "oval", cx, 120, "开始")
    c.place_below("keep", "box", "s", "ŷ 留 UB；禁止 DataCopy→GM\nDuplicate(acc, 0, N)", cx=cx, opt=1)
    c.down("s", "keep")
    c.place_below("pb0", "box", "keep", "PipeBarrier<PIPE_V>；j ← 0", cx=cx)
    c.down("keep", "pb0")
    c.place_below("jd", "dia", "pb0", "j < k ?", cx=cx)
    c.down("pb0", "jd")

    keys = c.loop_right(
        "jd",
        [
            ("dc", "DataCopy(f ← Â[p,j])\nDataCopy(g ← ŷ[j])\nPipeBarrier", 1),
            ("bm", "BasemulAdd(acc, f, g, …)\n（Gather/Mul/BarrettRed128/打包）", 2),
            ("jinc", "j ← j + 1", 0),
        ],
        lx=lx,
        rail=rail,
        back_lab="下一 j",
    )
    spine_after_loop(c, keys, "jd", "bc", "û[p] ← BarrettCanonical(acc)", cx=cx)
    no_down(c, "jd", "bc")
    c.place_below(
        "inv0",
        "box",
        "bc",
        "同核 InvNtt：data ← û[p]\n"
        "useSpare ← 0；stage ← 6",
        cx=cx,
        opt=3,
    )
    c.down("bc", "inv0")
    c.place_below("isd", "dia", "inv0", "stage ≥ 0 ?", cx=cx)
    c.down("inv0", "isd")

    ia_t = "Butterfly（逆；半长 128）\n（Mul/Muls/Shift/Add/Sub；含 ×½）"
    ia_rw, ia_rh = c.measure(ia_t)
    c.add("ia", "box", lx, c.n["isd"].cy, ia_t, rw=ia_rw, rh=ia_rh, opt=3)
    mid = (c.n["isd"].right() + c.n["ia"].left()) / 2
    c.poly(
        [(c.n["isd"].right(), c.n["isd"].cy), (mid, c.n["isd"].cy), (mid, c.n["ia"].cy), (c.n["ia"].left(), c.n["ia"].cy)],
        (1, 0),
        lab="是",
        lab_at=(c.n["isd"].right() + 22, c.n["isd"].cy - 30),
    )
    sgt_rw, sgt_rh = c.measure("stage > 0 ?", "dia")
    c.add("sgt", "dia", lx, c.n["ia"].bot() + EDGE + sgt_rh, "stage > 0 ?", rw=sgt_rw, rh=sgt_rh)
    c.down("ia", "sgt")

    ig_t = "Gather(dst ← src, map[…])\nuseSpare ← 1 − useSpare"
    ig_rw, ig_rh = c.measure(ig_t)
    c.add("igath", "box", lx2, c.n["sgt"].cy, ig_t, rw=ig_rw, rh=ig_rh, opt=3)
    c.poly(
        [(c.n["sgt"].right(), c.n["sgt"].cy), (c.n["igath"].left(), c.n["sgt"].cy)],
        (1, 0),
        lab="是",
        lab_at=(c.n["sgt"].right() + 16, c.n["sgt"].cy - 28),
    )

    sdec_t = "stage ← stage − 1"
    sdec_rw, sdec_rh = c.measure(sdec_t)
    c.add("sdec", "box", lx, c.n["sgt"].bot() + EDGE + sdec_rh, sdec_t, rw=sdec_rw, rh=sdec_rh)
    no_down(c, "sgt", "sdec")
    c.poly(
        [
            (c.n["igath"].cx, c.n["igath"].bot()),
            (c.n["igath"].cx, c.n["sdec"].cy),
            (c.n["sdec"].right(), c.n["sdec"].cy),
        ],
        (-1, 0),
    )
    c.poly(
        [
            (c.n["sdec"].cx, c.n["sdec"].bot()),
            (c.n["sdec"].cx, c.n["sdec"].bot() + 52),
            (rail, c.n["sdec"].bot() + 52),
            (rail, c.n["isd"].cy),
            (c.n["isd"].left(), c.n["isd"].cy),
        ],
        (1, 0),
        lab="下一 stage",
        lab_at=(rail + 12, c.n["sdec"].bot() + 12),
        color="#1565C0",
    )

    tail_t = "BarrettCanonical(cur)\nu ← cur + e1；BarrettCanonical"
    _, tail_rh = c.measure(tail_t)
    c.add(
        "tail",
        "box",
        cx,
        max(c.n["sdec"].bot(), c.n["igath"].bot(), c.n["isd"].bot()) + EDGE + tail_rh,
        tail_t,
    )
    no_down(c, "isd", "tail")
    c.place_below("end", "oval", "tail", "结束", cx=cx)
    c.down("tail", "end")
    y = c.legend(
        [
            (1, "权威态留 UB", "ŷ/acc 不落 GM；循环内 DataCopy 仅取 Â/ŷ 切片"),
            (2, "BasemulAdd", "与算法 alg:910-fuse 同名；内含 Gather/Mul/BarrettRed128"),
            (3, "同核 InvNtt", "与 O2 同组分：Butterfly + Gather/map + useSpare"),
        ],
        c.n["end"].bot() + 56,
    )
    c.save(["fig-910-o3-ub"], y)


# ---------------------------------------------------------------------------
# O4 — rej sampling: outer candidate loop + inner d1/d2 diamonds
# ---------------------------------------------------------------------------
def render_o4():
    # Names/control match alg:910-samplentt (n,t,Z,a,d1,d2; t←t+3; while n<N).
    c = roomy(2200, 3000, "O4：SampleNTT（设备侧 XOF + 拒绝采样）")
    cx, lx, rail, lx_set = 520, 1200, 100, 1680

    c.add("s", "oval", cx, 120, "开始")
    c.place_below("host", "box", "s", "Host 仅下发 ρ（及下标 j,i）\n无 Â 整幅 DataCopy H2D", cx=cx, opt=1)
    c.down("s", "host")
    c.place_below(
        "shake",
        "box",
        "host",
        "X ← SHAKE128.Init()\n"
        "Absorb(X, ρ‖j‖i)；Finalize(X)\n"
        "Z ← Squeeze(X, 672)",
        cx=cx,
        opt=2,
    )
    c.down("host", "shake")
    c.place_below("init", "box", "shake", "n ← 0；t ← 0", cx=cx)
    c.down("shake", "init")
    c.place_below("dec", "dia", "init", "n < N ?", cx=cx)
    c.down("init", "dec")

    parse_t = "若 t+3 > |Z|：Z ← Z‖Squeeze(…)\n" "取 Z[t..t+2] 拆出 d1, d2\n" "t ← t + 3"
    c.add("parse", "box", lx, c.n["dec"].cy, parse_t, opt=2)
    c.poly(
        [(c.n["dec"].right(), c.n["dec"].cy), (c.n["parse"].left(), c.n["dec"].cy)],
        (1, 0),
        lab="是",
        lab_at=(c.n["dec"].right() + 18, c.n["dec"].cy - 28),
    )

    d1_rw, d1_rh = c.measure("d1 < q ?", "dia")
    c.add("d1", "dia", lx, c.n["parse"].bot() + EDGE + d1_rh, "d1 < q ?", rw=d1_rw, rh=d1_rh)
    c.down("parse", "d1")
    set1_t = "a[n] ← d1\nn ← n + 1"
    set1_rw, set1_rh = c.measure(set1_t)
    c.add("set1", "box", lx_set, c.n["d1"].cy, set1_t, rw=set1_rw, rh=set1_rh, opt=3)
    c.right("d1", "set1", lab="是")

    d2_t = "d2 < q 且\nn < N ?"
    d2_rw, d2_rh = c.measure(d2_t, "dia")
    cy_d2 = max(c.n["d1"].bot(), c.n["set1"].bot()) + EDGE + d2_rh
    c.add("d2", "dia", lx, cy_d2, d2_t, rw=d2_rw, rh=d2_rh)
    no_down(c, "d1", "d2")
    mid_y = (c.n["set1"].bot() + c.n["d2"].cy) / 2
    c.poly(
        [
            (c.n["set1"].cx, c.n["set1"].bot()),
            (c.n["set1"].cx, mid_y),
            (c.n["d2"].cx, mid_y),
            (c.n["d2"].cx, c.n["d2"].top()),
        ],
        (0, 1),
    )
    set2_t = "a[n] ← d2\nn ← n + 1"
    set2_rw, set2_rh = c.measure(set2_t)
    c.add("set2", "box", lx_set, c.n["d2"].cy, set2_t, rw=set2_rw, rh=set2_rh, opt=3)
    c.right("d2", "set2", lab="是")

    # both branches rejoin then back-edge to while n<N
    join_y = max(c.n["d2"].bot(), c.n["set2"].bot()) + 40
    c.poly(
        [(c.n["d2"].cx, c.n["d2"].bot()), (c.n["d2"].cx, join_y)],
        (0, 1),
        lab="否",
        lab_at=(c.n["d2"].cx + 14, c.n["d2"].bot() + 16),
    )
    # remove tip from 否 path mid-join: redraw without tip clutter by covering with merge bar
    c.d.line([(c.n["set2"].cx, c.n["set2"].bot()), (c.n["set2"].cx, join_y), (c.n["d2"].cx, join_y)], fill="#111", width=3)
    c.poly(
        [
            (c.n["d2"].cx, join_y),
            (c.n["d2"].cx, join_y + 36),
            (rail, join_y + 36),
            (rail, c.n["dec"].cy),
            (c.n["dec"].left(), c.n["dec"].cy),
        ],
        (1, 0),
        lab="下一候选",
        lab_at=(rail + 10, join_y + 8),
        color="#1565C0",
    )

    ret_t = "return a\n（Â[i,j]←a；同核衔接后续）"
    _, ret_rh = c.measure(ret_t)
    c.add("ret", "box", cx, max(join_y, c.n["dec"].bot()) + EDGE + ret_rh, ret_t)
    no_down(c, "dec", "ret")
    c.place_below("e", "oval", "ret", "结束", cx=cx)
    c.down("ret", "e")
    y = c.legend(
        [
            (1, "Host 薄输入", "只下发 ρ 与下标 (j,i)"),
            (2, "核内 XOF", "Absorb(ρ‖j‖i) + Squeeze → Z（672 B）"),
            (3, "拒绝采样写入", "d1/d2<q 则 a[n]←d；直到 n=N"),
        ],
        c.n["e"].bot() + 48,
    )
    c.save(["fig-910-o4-samplentt"], y)


# ---------------------------------------------------------------------------
# O5 — expand PackCompress into vector ops + p-loop
# ---------------------------------------------------------------------------
def render_o5():
    c = roomy(2100, 2600, "O5：AscendC 操作流（Compress 微操作 + p 循环）")
    cx, lx, rail = 520, 1320, 100

    c.add("s", "oval", cx, 120, "开始")
    c.place_below("ready", "box", "s", "u 已在 UB\n（InvNtt + e1 同核产物）", cx=cx, opt=1)
    c.down("s", "ready")
    c.place_below("p0", "box", "ready", "p ← 0\ndst ← GM 输出槽（c1 段）", cx=cx)
    c.down("ready", "p0")
    c.place_below("pd", "dia", "p0", "p < k ?", cx=cx)
    c.down("p0", "pd")

    keys = c.loop_right(
        "pd",
        [
            ("load", "以 u[p] 为源\n（不另 LaunchKernel）", 1),
            ("cmp", "PackCompressU：\nCompress_{du}(u[p])", 2),
            ("pack", "ByteEncode 写入 dst\n（拼入 c1）", 2),
            ("pb", "PipeBarrier<PIPE_V>", 0),
            ("pinc", "p ← p + 1；dst 前进", 0),
        ],
        lx=lx,
        rail=rail,
        back_lab="下一 p",
    )
    spine_after_loop(c, keys, "pd", "v", "PackCompressV：Compress_{dv}(v)\nByteEncode 写入 c2", cx=cx, opt=2)
    no_down(c, "pd", "v")
    c.place_below("out", "box", "v", "return c ← c1‖c2（落 GM）\n无二次 Launch / Synchronize", cx=cx, opt=3)
    c.down("v", "out")
    c.place_below("e", "oval", "out", "结束", cx=cx)
    c.down("out", "e")
    y = c.legend(
        [
            (1, "同核承接", "直接用 UB 中 u/v，不另开 launch"),
            (2, "PackCompressU/V", "与正文手段同名：Compress + ByteEncode"),
            (3, "一次写出", "c=c1‖c2 落 GM；无尾段二次启动"),
        ],
        c.n["e"].bot() + 48,
    )
    c.save(["fig-910-o5-compress"], y)


# ---------------------------------------------------------------------------
# O1 — ACL control: one Launch; device loops of AscendC ops
# ---------------------------------------------------------------------------
def render_o1():
    c = roomy(2300, 5400, "O1：ACL/AscendC 控制流（单 Launch；与 alg:910-aiv 同名同序）")
    cx, lx, rail = 520, 1380, 100

    c.add("s", "oval", cx, 120, "开始(Host)")
    c.place_below("prep", "box", "s", "准备 GM：ek/m/r 与输出槽", cx=cx)
    c.down("s", "prep")
    c.place_below("launch", "box", "prep", "aclrtLaunchKernel\n(AIV-only, blockDim=1)", cx=cx, opt=1)
    c.down("prep", "launch")
    c.place_below(
        "ubin",
        "box",
        "launch",
        "DataCopy(rt/map/γ → UB)；PipeBarrier\n"
        "DataCopy(ekLocal,rLocal → UB)；PipeBarrier\n"
        "(t̂, ρ) ← ByteDecode₁₂(ek)",
        cx=cx,
        opt=2,
    )
    c.down("launch", "ubin")
    # Bounds match alg:910-aiv: i,j,p ← 0..k-1 (step +1; j wraps then i++).
    c.place_below("ij0", "box", "ubin", "i ← 0；j ← 0\n（扫 Â 的 k×k 格点）", cx=cx)
    c.down("ubin", "ij0")
    c.place_below("ijd", "dia", "ij0", "i < k ?", cx=cx)
    c.down("ij0", "ijd")

    # same-color serial ops merged into one box (O3-style); keep control/opt3 separate
    keys_a = c.loop_right(
        "ijd",
        [
            ("seed", "拼 ρ‖j‖i（SampleNTT 输入）", 0),
            (
                "agen",
                "Â[i,j] ← SampleNTT(ρ, j, i)\n"
                "（设备侧 XOF+rej；见 O4 / alg:910-samplentt）",
                2,
            ),
            (
                "ijinc",
                "j ← j + 1\n"
                "若 j = k：j ← 0，i ← i + 1",
                0,
            ),
        ],
        lx=lx,
        rail=rail,
        back_lab="下一格点",
    )
    spine_after_loop(c, keys_a, "ijd", "cbd", "(r', e1, e2) ← CBD(r)", cx=cx, opt=2)
    no_down(c, "ijd", "cbd")
    c.place_below("y0", "box", "cbd", "j ← 0   （ŷ ← FwdNtt(r')）", cx=cx)
    c.down("cbd", "y0")
    c.place_below("yd", "dia", "y0", "j < k ?", cx=cx)
    c.down("y0", "yd")

    keys_y = c.loop_right(
        "yd",
        [
            (
                "yntt",
                "ŷ[j] ← FwdNtt(r'[j])\n"
                "（data/spare、Butterfly、Gather/map；见 O2）",
                2,
            ),
            ("yj", "j ← j + 1", 0),
        ],
        lx=lx,
        rail=rail,
        back_lab="下一 j",
    )
    spine_after_loop(c, keys_y, "yd", "p0", "p ← 0   （行累加 û[p]）", cx=cx)
    no_down(c, "yd", "p0")
    c.place_below("pd", "dia", "p0", "p < k ?", cx=cx)
    c.down("p0", "pd")

    keys_p = c.loop_right(
        "pd",
        [
            (
                "prow",
                "acc ← 0\n"
                "for j=0..k−1:\n"
                "  BasemulAdd(acc, Â[p,j], ŷ[j])\n"
                "û[p] ← BarrettCanonical(acc)",
                2,
            ),
            ("pinc", "p ← p + 1", 0),
        ],
        lx=lx,
        rail=rail,
        back_lab="下一 p",
    )
    spine_after_loop(
        c,
        keys_p,
        "pd",
        "u",
        "u ← InvNtt(û) + e1",
        cx=cx,
        opt=2,
    )
    no_down(c, "pd", "u")
    c.place_below(
        "v",
        "box",
        "u",
        "acc_v ← 0；for j=0..k−1: BasemulAdd(acc_v, t̂[j], ŷ[j])\n"
        "v ← InvNtt(BarrettCanonical(acc_v)) + e2 + Decompress1(m)",
        cx=cx,
        opt=2,
    )
    c.down("u", "v")
    c.place_below(
        "pack",
        "box",
        "v",
        "c1 ← Compress_{du}(u)；c2 ← Compress_{dv}(v)\n"
        "return c ← c1‖c2（写 GM）",
        cx=cx,
        opt=3,
    )
    c.down("v", "pack")
    c.place_below("sync", "box", "pack", "Host: aclrtSynchronize（仅一次）", cx=cx, opt=3)
    c.down("pack", "sync")
    c.place_below("e", "oval", "sync", "结束", cx=cx)
    c.down("sync", "e")
    y = c.legend(
        [
            (1, "一次 LaunchKernel", "blockDim=1；中途不再 Launch"),
            (2, "设备内全链", "SampleNTT / CBD / FwdNtt / BasemulAdd / InvNtt"),
            (3, "同核 Compress + 一次 Sync", "c1‖c2 写出后 Host Synchronize"),
        ],
        c.n["e"].bot() + 48,
    )
    c.save(["fig-910-o1-launch"], y)


# ---------------------------------------------------------------------------
# fullchip — parallel fork, not serial N instances
# ---------------------------------------------------------------------------
def render_fullchip():
    c = roomy(2200, 2400, "满核：并行控制流（GetBlockIdx 分支——非 N 次串行）")
    cx, lx, lx_idle = 700, 1450, 280

    c.add("s", "oval", cx, 120, "开始(Host)")
    c.place_below("prep", "box", "s", "为 b=0..N-1 分配\nIn[b], Out[b]（per-instance）", cx=cx)
    c.down("s", "prep")
    c.place_below("launch", "box", "prep", "aclrtLaunchKernel(blockDim=N)", cx=cx, opt=1)
    c.down("prep", "launch")
    c.place_below("bid", "box", "launch", "各 block 同时：\nbid ← GetBlockIdx()", cx=cx, opt=2)
    c.down("launch", "bid")
    c.place_below("chk", "dia", "bid", "bid < N ?", cx=cx)
    c.down("bid", "chk")

    # YES: work path (right). NO direct spine from diamond → Sync.
    run_t = "RunOneInstance(In[bid], Out[bid], LUT)\n（同构 O1–O5 全链）"
    run_rw, run_rh = c.measure(run_t)
    c.add("run", "box", lx, c.n["chk"].cy, run_t, rw=run_rw, rh=run_rh, opt=2)
    mid = (c.n["chk"].right() + c.n["run"].left()) / 2
    c.poly(
        [(c.n["chk"].right(), c.n["chk"].cy), (mid, c.n["chk"].cy), (mid, c.n["run"].cy), (c.n["run"].left(), c.n["run"].cy)],
        (1, 0),
        lab="是（并行）",
        lab_at=(c.n["chk"].right() + 12, c.n["chk"].cy - 28),
    )

    # NO: idle path (left)
    idle_t = "空 block：直接结束本 block\n（不写 Out[bid]）"
    idle_rw, idle_rh = c.measure(idle_t)
    c.add("idle", "box", lx_idle, c.n["chk"].cy, idle_t, rw=idle_rw, rh=idle_rh)
    mid_l = (c.n["idle"].right() + c.n["chk"].left()) / 2
    c.poly(
        [(c.n["chk"].left(), c.n["chk"].cy), (mid_l, c.n["chk"].cy), (mid_l, c.n["idle"].cy), (c.n["idle"].right(), c.n["idle"].cy)],
        (-1, 0),
        lab="否",
        lab_at=(c.n["chk"].left() - 48, c.n["chk"].cy - 28),
    )

    # Explicit converge bar below both branches, then one arrow into Host Sync.
    # (Avoid a vertical spine under the diamond — that looked like a third path.)
    join_t = "Host: aclrtSynchronize（一次）\n（等全部 block 结束）"
    join_rw, join_rh = c.measure(join_t)
    merge_y = max(c.n["run"].bot(), c.n["idle"].bot()) + 56
    cy_join = merge_y + EDGE + join_rh
    c.add("join", "box", cx, cy_join, join_t, rw=join_rw, rh=join_rh, opt=3)

    # both branches → merge bar (no mid-bar arrowheads); only tip into Sync
    c.d.line([(c.n["idle"].cx, c.n["idle"].bot()), (c.n["idle"].cx, merge_y)], fill="#111", width=3)
    c.d.line([(c.n["run"].cx, c.n["run"].bot()), (c.n["run"].cx, merge_y)], fill="#111", width=3)
    c.d.line([(c.n["idle"].cx, merge_y), (c.n["run"].cx, merge_y)], fill="#111", width=3)
    c.d.text((cx + 14, merge_y - 28), "全部 block 汇合", fill="#C62828", font=c.Flab)
    c.poly([(cx, merge_y), (cx, c.n["join"].top())], (0, 1))

    c.place_below("stat", "box", "join", "计 T_N；算 η、op/s", cx=cx, opt=3)
    c.down("join", "stat")
    c.place_below("e", "oval", "stat", "结束", cx=cx)
    c.down("stat", "e")
    y = c.legend(
        [
            (1, "一次卡级 Launch", "blockDim=N，非 N 次串行 Launch"),
            (2, "按 blockIdx 并行", "GetBlockIdx；bid<N 才跑 AscendC 操作流"),
            (3, "一次 Sync + 统计", "左右分支汇合后统一 Synchronize"),
        ],
        c.n["e"].bot() + 48,
    )
    c.save(["fig-910-fullchip-flow"], y)


# ---------------------------------------------------------------------------
# Cube — poly loop with SoftSync / MMAD
# ---------------------------------------------------------------------------
def render_cube():
    # Align with alg:910-ntt: R_bid, f, x, E, M0/M1, C0/C1, RouteA_mod(merge(...),q)
    c = roomy(2200, 3000, "Cube Tag5T：AscendC/AIC 操作流（poly 循环 + SoftSync）")
    cx, lx, rail = 520, 1320, 100

    c.add("s", "oval", cx, 120, "开始")
    c.place_below("bid", "box", "s", "bid ← GetBlockIdx()\n按整 poly 划分 R_bid", cx=cx)
    c.down("s", "bid")
    c.place_below("f0", "box", "bid", "取 R_bid 中下一 poly：f", cx=cx)
    c.down("bid", "f0")
    c.place_below("fd", "dia", "f0", "R_bid 中还有\n未处理的 f ?", cx=cx)
    c.down("f0", "fd")

    keys = c.loop_right(
        "fd",
        [
            (
                "stage1",
                "for x ← 0 .. N−1：\n"
                "  v ← f[x]\n"
                "  ℓ ← v−(v≫6)·64；h ← v≫6\n"
                "  写入 int8 左矩阵 E",
                1,
            ),
            ("finc", "取 R_bid 中下一个 f", 0),
        ],
        lx=lx,
        rail=rail,
        back_lab="下一 f",
    )
    spine_after_loop(c, keys, "fd", "sy1", "SoftSync（等全部 AIV 完成 Stage1）", cx=cx, opt=2)
    no_down(c, "fd", "sy1")
    c.place_below("mm", "box", "sy1", "C0 ← MMAD(E, M0)\nC1 ← MMAD(E, M1)", cx=cx, opt=3)
    c.down("sy1", "mm")
    c.place_below("sy2", "box", "mm", "SoftSync（等 AIC）\nAIV pack C0, C1", cx=cx, opt=2)
    c.down("mm", "sy2")
    c.place_below("g0", "dia", "sy2", "本 AIV 内还有\npoly 待 merge ?", cx=cx)
    c.down("sy2", "g0")

    merge_t = "for x ← 0 .. N−1：\n" "  f̂[x] ← RouteA_mod(merge(C0[x], C1[x]), q)"
    merge_rw, merge_rh = c.measure(merge_t)
    c.add("merge", "box", lx, c.n["g0"].cy, merge_t, rw=merge_rw, rh=merge_rh, opt=1)
    ginc_t = "下一 poly"
    ginc_rw, ginc_rh = c.measure(ginc_t)
    c.add("ginc", "box", lx, c.n["merge"].bot() + EDGE + ginc_rh, ginc_t, rw=ginc_rw, rh=ginc_rh)
    mid = (c.n["g0"].right() + c.n["merge"].left()) / 2
    c.poly(
        [(c.n["g0"].right(), c.n["g0"].cy), (mid, c.n["g0"].cy), (mid, c.n["merge"].cy), (c.n["merge"].left(), c.n["merge"].cy)],
        (1, 0),
        lab="是",
        lab_at=(c.n["g0"].right() + 18, c.n["g0"].cy - 28),
    )
    c.down("merge", "ginc")
    c.poly(
        [
            (c.n["ginc"].cx, c.n["ginc"].bot()),
            (c.n["ginc"].cx, c.n["ginc"].bot() + 52),
            (rail, c.n["ginc"].bot() + 52),
            (rail, c.n["g0"].cy),
            (c.n["g0"].left(), c.n["g0"].cy),
        ],
        (1, 0),
        lab="回判",
        lab_at=(rail + 10, c.n["ginc"].bot() + 10),
        color="#1565C0",
    )

    end_rw, end_rh = c.measure("结束", "oval")
    c.add("e", "oval", cx, max(c.n["ginc"].bot(), c.n["g0"].bot()) + EDGE + end_rh, "结束：return F̂", rw=end_rw, rh=end_rh)
    no_down(c, "g0", "e")
    y = c.legend(
        [
            (1, "AIV limb/merge", "Stage1 写 E；Stage3 RouteA_mod(merge(C0,C1),q)"),
            (2, "SoftSync", "AIV↔AIC 阶段屏障"),
            (3, "AIC MMAD", "C0/C1 ← MMAD(E, M0/M1)"),
        ],
        c.n["e"].bot() + 48,
    )
    c.save(["fig-910-cube-flow"], y)


# ---------------------------------------------------------------------------
# e2e — nested loop diamonds on one spine (not a serial chain)
# ---------------------------------------------------------------------------
def render_e2e():
    c = roomy(2100, 3400, "单核 AIV 全链：嵌套循环脊（与 alg:910-aiv / O1–O5 同名）")
    cx, lx, rail = 520, 1320, 100

    c.add("s", "oval", cx, 120, "开始")
    c.place_below("l", "box", "s", "aclrtLaunchKernel ×1", cx=cx, opt=1)
    c.down("s", "l")
    c.place_below("a", "box", "l", "DataCopy 输入/LUT\nPipeBarrier", cx=cx, opt=2)
    c.down("l", "a")
    c.place_below("d1", "dia", "a", "i < k ?\n（扫 Â[i,j]）", cx=cx)
    c.down("a", "d1")
    k1 = c.loop_right(
        "d1",
        [
            ("b1", "Â[i,j] ← SampleNTT(ρ,j,i)\n（见 O4 / alg:910-samplentt）", 2),
            (
                "b1i",
                "j ← j + 1\n"
                "若 j = k：j ← 0，i ← i + 1",
                0,
            ),
        ],
        lx=lx,
        rail=rail,
        back_lab="下一格点",
    )

    cbd_rw, cbd_rh = c.measure("(r',e1,e2) ← CBD(r)")
    c.add(
        "cbd",
        "box",
        cx,
        max(c.n[k1[-1]].bot(), c.n["d1"].bot()) + EDGE + cbd_rh,
        "(r',e1,e2) ← CBD(r)",
        rw=cbd_rw,
        rh=cbd_rh,
        opt=2,
    )
    no_down(c, "d1", "cbd")
    c.place_below("d2", "dia", "cbd", "j < k ?\n（ŷ ← FwdNtt）", cx=cx)
    c.down("cbd", "d2")
    k2 = c.loop_right(
        "d2",
        [
            ("b2", "ŷ[j] ← FwdNtt(r'[j])\n（Gather/Butterfly；见 O2）", 2),
            ("b2i", "j ← j + 1", 0),
        ],
        lx=lx,
        rail=rail,
        back_lab="下一 j",
    )

    d3_rw, d3_rh = c.measure("p < k ?\n（û 行累加）", "dia")
    c.add(
        "d3",
        "dia",
        cx,
        max(c.n[k2[-1]].bot(), c.n["d2"].bot()) + EDGE + d3_rh,
        "p < k ?\n（û 行累加）",
        rw=d3_rw,
        rh=d3_rh,
    )
    no_down(c, "d2", "d3")
    k3 = c.loop_right(
        "d3",
        [
            (
                "b3",
                "BasemulAdd(acc, Â[p,j], ŷ[j])…\n"
                "û[p] ← BarrettCanonical（见 O3）",
                2,
            ),
            ("b3i", "p ← p + 1", 0),
        ],
        lx=lx,
        rail=rail,
        back_lab="下一 p",
    )

    spine_after_loop(
        c,
        k3,
        "d3",
        "uv",
        "u ← InvNtt(û)+e1；v 路径同构\n"
        "c ← Compress(u)‖Compress(v)（见 O5）",
        cx=cx,
        opt=3,
    )
    no_down(c, "d3", "uv")
    c.place_below("f", "box", "uv", "aclrtSynchronize ×1", cx=cx, opt=3)
    c.down("uv", "f")
    c.place_below("g", "oval", "f", "结束", cx=cx)
    c.down("f", "g")
    y = c.legend(
        [
            (1, "单次 Launch", "全链只启动一次"),
            (2, "设备内循环脊", "菱形条件与 O1/算法同名：i/j/p < k"),
            (3, "同核 Compress + 一次 Sync", "写出 c 后才 Synchronize"),
        ],
        c.n["g"].bot() + 48,
    )
    c.save(["fig-910-aiv-e2e"], y)


if __name__ == "__main__":
    render_o1()
    render_o2()
    render_o3()
    render_o4()
    render_o5()
    render_fullchip()
    render_cube()
    render_e2e()
