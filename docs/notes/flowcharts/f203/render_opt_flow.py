#!/usr/bin/env python3
"""910B3 opt flowcharts — O2 layout grammar:
- diamond ON the center spine
- loop body = RIGHT column of concrete AscendC/ACL ops (no algo-function names)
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
    def __init__(self, w, h, title):
        self.W, self.H = w, h
        self.im = Image.new("RGB", (w, h), "#FFFFFF")
        self.d = ImageDraw.Draw(self.im)
        self.d.rectangle([0, 0, w, 52], fill="#1565C0")
        self.d.text((16, 12), title, fill="#FFF", font=FB)
        self.n: Dict[str, Node] = {}

    def ctext(self, cx, cy, text, f, fill="#000"):
        lines = text.split("\n")
        sizes = [ts(self.d, line, f) for line in lines]
        th = sum(h for _, h in sizes) + max(0, len(lines) - 1) * 2
        y = cy - th / 2
        for line, (w, h) in zip(lines, sizes):
            self.d.text((cx - w / 2, y), line, fill=fill, font=f)
            y += h + 2

    def add(self, key, kind, cx, cy, text, rw=None, rh=None, opt=0):
        if rw is None:
            tw = max(ts(self.d, ln, FS)[0] for ln in text.split("\n"))
            rw = max(78, tw // 2 + 24)
        if rh is None:
            nlines = text.count("\n") + 1
            rh = 18 + 12 * nlines
            if kind == "dia":
                rh = max(40, rh + 8)
                rw = max(88, rw + 8)
            if kind == "oval":
                rw, rh = 48, 22
        node = Node(kind, cx, cy, rw, rh, text, opt)
        self.n[key] = node
        self._draw(node)
        return node

    def _draw(self, n: Node):
        if n.kind == "oval":
            self.d.ellipse([n.left(), n.top(), n.right(), n.bot()], fill="#F5F5F5", outline="#000", width=3)
            self.ctext(n.cx, n.cy, n.text, FB)
        elif n.kind == "dia":
            pts = [(n.cx, n.top()), (n.right(), n.cy), (n.cx, n.bot()), (n.left(), n.cy)]
            self.d.polygon(pts, fill="#FFFDE7", outline="#000")
            self.d.line(pts + [pts[0]], fill="#000", width=3)
            self.ctext(n.cx, n.cy, n.text, FS)
        else:
            fill, stroke, w = ("#FFF", "#000", 2)
            if n.opt:
                fill, stroke = OPT[n.opt]
                w = 4
            self.d.rectangle([n.left(), n.top(), n.right(), n.bot()], fill=fill, outline=stroke, width=w)
            self.ctext(n.cx, n.cy, n.text, FS)
            if n.opt:
                bx, by = n.left() - 26, n.top() - 2
                self.d.ellipse([bx, by, bx + 22, by + 22], fill=OPT[n.opt][1])
                mw, _ = ts(self.d, str(n.opt), FMARK)
                self.d.text((bx + 11 - mw / 2, by + 1), str(n.opt), fill="#FFF", font=FMARK)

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
            self.d.text((a.cx + 8, (a.bot() + b.top()) / 2 - 8), lab, fill="#C62828", font=FS)

    def right(self, a, b, lab=None):
        a, b = self.n[a], self.n[b]
        y = a.cy
        self.d.line([(a.right(), y), (b.left(), y)], fill="#111", width=3)
        self.tip(b.left(), y, 1, 0)
        if lab:
            w, _ = ts(self.d, lab, FS)
            self.d.text(((a.right() + b.left()) / 2 - w / 2, y - 20), lab, fill="#C62828", font=FS)

    def poly(self, pts, tip_dir, lab=None, lab_at=None, color="#111"):
        for p, q in zip(pts, pts[1:]):
            self.d.line([p, q], fill=color, width=3)
        self.tip(pts[-1][0], pts[-1][1], tip_dir[0], tip_dir[1])
        if lab:
            x, y = lab_at or pts[len(pts) // 2]
            self.d.text((x, y), lab, fill="#C62828", font=FS)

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
        gap: float = 72,
    ) -> List[str]:
        """O2-style: YES from diamond → right column → left-rail back to diamond."""
        dia = self.n[dia_key]
        keys: List[str] = []
        # body starts level with diamond (like O2), then stacks downward
        y0 = dia.cy
        for i, (k, text, opt) in enumerate(body):
            cy = y0 + i * gap
            self.add(k, "box", lx, cy, text, opt=opt)
            keys.append(k)
        # enter first body from diamond right
        first = self.n[keys[0]]
        mid = (dia.right() + first.left()) / 2
        self.poly(
            [(dia.right(), dia.cy), (mid, dia.cy), (mid, first.cy), (first.left(), first.cy)],
            (1, 0),
            lab=yes_lab,
            lab_at=(dia.right() + 6, dia.cy - 20),
        )
        for a, b in zip(keys, keys[1:]):
            self.down(a, b)
        last = self.n[keys[-1]]
        # back-edge: down a bit → left rail → up to diamond left
        self.poly(
            [
                (last.cx, last.bot()),
                (last.cx, last.bot() + 28),
                (rail, last.bot() + 28),
                (rail, dia.cy),
                (dia.left(), dia.cy),
            ],
            (1, 0),
            lab=back_lab,
            lab_at=(rail + 8, last.bot() + 4),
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
            font=FN,
        )
        y = y0 + 42
        for opt, title, detail in rows:
            fill, stroke = OPT[opt]
            self.d.rectangle([50, y, 86, y + 24], fill=fill, outline=stroke, width=3)
            self.d.ellipse([96, y, 120, y + 24], fill=stroke)
            mw, _ = ts(self.d, str(opt), FMARK)
            self.d.text((108 - mw / 2, y + 2), str(opt), fill="#FFF", font=FMARK)
            self.d.text((132, y + 2), f"{title} — {detail}", fill="#212121", font=FN)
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


# ---------------------------------------------------------------------------
# O2 — stage loop + expand Butterfly / BarrettCanonical into AscendC ops
# ---------------------------------------------------------------------------
def render_o2():
    c = C(1600, 2100, "O2：AscendC 操作流（展开 Butterfly / BarrettCanonical 微操作）")
    cx, lx, rail = 400, 1080, 110
    y = 95
    c.add("s", "oval", cx, y, "开始")
    y += 65
    c.add("load", "box", cx, y, "装入 data[256]；绑定 rt、map")
    c.down("s", "load")
    y += 75
    c.add("us0", "box", cx, y, "useSpare ← 0", opt=1)
    c.down("load", "us0")
    y += 75
    c.add("st0", "box", cx, y, "stage ← 0")
    c.down("us0", "st0")
    y += 85
    c.add("sd", "dia", cx, y, "stage ≤ 6 ?")
    c.down("st0", "sd")

    body = [
        ("sel", "选 src/dst\n（按 useSpare）", 1),
        ("gath", "若 stage>0：\nGather(dst←src, map[..])", 3),
        ("bf0", "Butterfly 展开 ↓", 2),
        ("bf1", "Mul(t, b, rt[stage·128])", 2),
        ("bf2", "Muls(s,t,-3327)；ShiftL/R 16\nMuls(s,s,3329)；Sub(t,t,s)", 2),
        ("bf3", "ShiftRight(t,16)\nSub(b,a,t)；Add(a,a,t)", 2),
        ("flip", "翻转 useSpare\nstage ← stage+1", 1),
    ]
    keys = c.loop_right("sd", body, lx=lx, rail=rail, back_lab="下一 stage", gap=70)

    y = max(c.n[keys[-1]].bot(), c.n["sd"].bot()) + 60
    c.add("g7", "box", cx, y, "Gather 末次 bit-rev\n(map[6·256])", opt=3)
    c.poly(
        [(c.n["sd"].cx, c.n["sd"].bot()), (c.n["sd"].cx, c.n["g7"].top())],
        (0, 1),
        lab="否",
        lab_at=(c.n["sd"].cx + 10, c.n["sd"].bot() + 8),
    )
    y += 85
    c.add("usf", "box", cx, y, "翻转 useSpare；cur←当前缓冲", opt=1)
    c.down("g7", "usf")
    y += 80
    c.add("bc0", "box", cx, y, "BarrettCanonical 展开 ↓")
    c.down("usf", "bc0")
    y += 75
    c.add("bc1", "box", cx, y, "PipeBarrier；Muls(s,cur,20159)\nAdds(+1<<25)；ShiftRight(26)")
    c.down("bc0", "bc1")
    y += 85
    c.add("bc2", "box", cx, y, "Muls(s,s,3329)；Sub(cur,cur,s)\nShiftRight(t,31)；补负→[0,q)")
    c.down("bc1", "bc2")
    y += 90
    c.add("sp", "dia", cx, y, "结果在 spare？")
    c.down("bc2", "sp")
    c.add("cp", "box", lx, c.n["sp"].cy, "DataCopy(data←spare)", opt=1)
    mid = (c.n["sp"].right() + c.n["cp"].left()) / 2
    c.poly(
        [(c.n["sp"].right(), c.n["sp"].cy), (c.n["cp"].left(), c.n["sp"].cy)],
        (1, 0),
        lab="是",
        lab_at=(c.n["sp"].right() + 6, c.n["sp"].cy - 18),
    )
    y += 90
    c.add("ret", "box", cx, y, "返回 data")
    c.poly(
        [(c.n["sp"].cx, c.n["sp"].bot()), (c.n["sp"].cx, c.n["ret"].top())],
        (0, 1),
        lab="否",
        lab_at=(c.n["sp"].cx + 10, c.n["sp"].bot() + 6),
    )
    c.poly(
        [
            (c.n["cp"].cx, c.n["cp"].bot()),
            (c.n["cp"].cx, c.n["ret"].cy),
            (c.n["ret"].right(), c.n["ret"].cy),
        ],
        (-1, 0),
    )
    y += 75
    c.add("e", "oval", cx, y, "结束")
    c.down("ret", "e")
    y = c.legend(
        [
            (1, "data/spare 交替", "useSpare 选缓冲；必要时 DataCopy 收回 data"),
            (2, "半长128 Butterfly 微操作", "Mul→Mont(Muls/Shift/Sub)→Sub/Add"),
            (3, "Gather 调度", "层间 map Gather；末次 bit-rev Gather"),
        ],
        c.n["e"].bot() + 30,
    )
    c.save(["fig-910-o2-ntt"], y)


# ---------------------------------------------------------------------------
# O3 — full BasemulAdd AscendC sequence in j-loop (more detail than before)
# ---------------------------------------------------------------------------
def render_o3():
    c = C(1650, 2400, "O3：AscendC 操作流（BasemulAdd / Barrett / InvNtt 微操作展开）")
    cx, lx, rail = 380, 1100, 100
    y = 95
    c.add("s", "oval", cx, y, "开始")
    y += 65
    c.add("keep", "box", cx, y, "确认 ŷ ∈ UB LocalTensor\n禁止 DataCopy(ŷ→GM)", opt=1)
    c.down("s", "keep")
    y += 85
    c.add("dup", "box", cx, y, "Duplicate(acc, 0, N)", opt=1)
    c.down("keep", "dup")
    y += 75
    c.add("pb0", "box", cx, y, "PipeBarrier<PIPE_V>")
    c.down("dup", "pb0")
    y += 70
    c.add("j0", "box", cx, y, "j ← 0")
    c.down("pb0", "j0")
    y += 80
    c.add("jd", "dia", cx, y, "j < K ?")
    c.down("j0", "jd")

    # Full BasemulAdd from aiv_encrypt.cpp — one AscendC op per box
    body = [
        ("dc", "DataCopy(data←Â[p,j])\nDataCopy(tmp←ŷ[j])", 1),
        ("pb1", "PipeBarrier<PIPE_ALL>", 0),
        ("g0", "Gather(a0,f,ge)；Gather(a1,f,go)\nGather(b0,g,ge)；Gather(b1,g,go)", 2),
        ("m0", "Mul(h0,a0,b0)；BarrettRed128(h0)", 2),
        ("m1", "Mul(h1,a1,b1)；BarrettRed128(h1)", 2),
        ("mg", "Mul(h1,h1,γ)；BarrettRed128(h1)", 2),
        ("c0", "Add(h0,h0,h1)；BarrettRed128\n→ c0", 2),
        ("m2", "Mul(h1,a0,b1)；BarrettRed128(h1)", 2),
        ("m3", "Mul(a0,a1,b0)；BarrettRed128(a0)", 2),
        ("c1", "Add(h1,h1,a0)；BarrettRed128\n→ c1", 2),
        ("pack", "DataCopy(spare←h0|h1)\nGather(f,spare,gp)；Add(acc,f)", 2),
        ("jinc", "j ← j + 1", 0),
    ]
    keys = c.loop_right("jd", body, lx=lx, rail=rail, back_lab="下一 j", gap=68)

    y = max(c.n[keys[-1]].bot(), c.n["jd"].bot()) + 55
    c.add("bc0", "box", cx, y, "BarrettCanonical(acc) 展开 ↓")
    c.poly(
        [(c.n["jd"].cx, c.n["jd"].bot()), (c.n["jd"].cx, c.n["bc0"].top())],
        (0, 1),
        lab="否",
        lab_at=(c.n["jd"].cx + 10, c.n["jd"].bot() + 10),
    )
    y += 75
    c.add("bc1", "box", cx, y, "PipeBarrier；Muls(s,acc,20159)\nAdds(+1<<25)；ShiftRight(26)")
    c.down("bc0", "bc1")
    y += 85
    c.add("bc2", "box", cx, y, "Muls(s,s,3329)；Sub(acc,acc,s)\n补符号 → û[p]∈[0,q)")
    c.down("bc1", "bc2")
    y += 90
    c.add("inv0", "box", cx, y, "同核 InvNtt 展开 ↓\n（仍在 UB）", opt=3)
    c.down("bc2", "inv0")
    y += 85
    c.add("invg", "box", cx, y, "Gather(spare←acc, imap[6·256])", opt=3)
    c.down("inv0", "invg")
    y += 80
    c.add("st0", "box", cx, y, "stage ← 6")
    c.down("invg", "st0")
    y += 80
    c.add("isd", "dia", cx, y, "stage ≥ 0 ?")
    c.down("st0", "isd")

    ibody = [
        ("ia", "Add(t,a,b)；Sub(s,a,b)\nMuls(·,kHalf)；PipeBarrier", 3),
        ("ib", "Mul(s,s,irt[stage·128])\nMont：Muls/Shift/Sub→b", 3),
        ("ic", "若 stage>0：Gather 逆层间\n翻转 ping；stage←stage-1", 3),
    ]
    ikeys = c.loop_right("isd", ibody, lx=lx, rail=rail, back_lab="下一 stage", gap=78)

    y = max(c.n[ikeys[-1]].bot(), c.n["isd"].bot()) + 55
    c.add("ibc", "box", cx, y, "BarrettCanonical(cur)\n（微操作同前）")
    c.poly(
        [(c.n["isd"].cx, c.n["isd"].bot()), (c.n["isd"].cx, c.n["ibc"].top())],
        (0, 1),
        lab="否",
        lab_at=(c.n["isd"].cx + 10, c.n["isd"].bot() + 8),
    )
    y += 85
    c.add("e1", "box", cx, y, "DataCopy(tmp←e1)；Add(acc,tmp)\nBarrettCanonical(acc)")
    c.down("ibc", "e1")
    y += 90
    c.add("end", "oval", cx, y, "结束")
    c.down("e1", "end")
    y = c.legend(
        [
            (1, "权威态留 UB", "ŷ/acc 不 DataCopy→GM；Duplicate(acc,0)"),
            (2, "BasemulAdd 全序列", "4×Gather → 各 Mul/BarrettRed128 → 拼 c0/c1 → 打包 Add(acc)"),
            (3, "同核 InvNtt 微操作", "逆 Gather + stage 逆蝶形(Add/Sub/Mont) + Barrett"),
        ],
        c.n["end"].bot() + 30,
    )
    c.save(["fig-910-o3-ub"], y)


# ---------------------------------------------------------------------------
# O4 — rej sampling: outer candidate loop + inner d1/d2 diamonds
# ---------------------------------------------------------------------------
def render_o4():
    c = C(1550, 1700, "O4：AscendC 操作流（Shake + 拒绝采样；双层菱形）")
    cx, lx, rail = 380, 980, 110
    y = 100
    c.add("s", "oval", cx, y, "开始")
    y += 65
    c.add("host", "box", cx, y, "Host 仅下发 ρ（短字节）\n无 Â 整幅 DataCopy H2D", opt=1)
    c.down("s", "host")
    y += 90
    c.add("seed", "box", cx, y, "拼 seed ← ρ‖j‖i")
    c.down("host", "seed")
    y += 75
    c.add("shake", "box", cx, y, "Shake128OneShot(xof,672,seed)\n或 Absorb / Squeeze", opt=2)
    c.down("seed", "shake")
    y += 90
    c.add("init", "box", cx, y, "nOut ← 0；t ← 0")
    c.down("shake", "init")
    y += 85
    c.add("dec", "dia", cx, y, "nOut < N\n且 t < CAND ?")
    c.down("init", "dec")

    # right column: parse → d1 diamond → set/skip → d2 diamond → set/skip → t++
    c.add("parse", "box", lx, c.n["dec"].cy, "取 xof[3t..3t+2]\n拆出 d1, d2", opt=3)
    mid = (c.n["dec"].right() + c.n["parse"].left()) / 2
    c.poly(
        [(c.n["dec"].right(), c.n["dec"].cy), (c.n["parse"].left(), c.n["dec"].cy)],
        (1, 0),
        lab="是",
        lab_at=(c.n["dec"].right() + 6, c.n["dec"].cy - 20),
    )

    yb = c.n["parse"].cy + 85
    c.add("d1", "dia", lx, yb, "d1 < q ?")
    c.down("parse", "d1")
    c.add("set1", "box", lx + 250, yb, "SetValue(nOut, d1)\nnOut ← nOut+1", opt=3)
    c.right("d1", "set1", lab="是")

    yb2 = yb + 110
    c.add("d2", "dia", lx, yb2, "d2 < q 且\nnOut < N ?")
    # merge from d1-no and set1 into d2
    c.poly(
        [(c.n["d1"].cx, c.n["d1"].bot()), (c.n["d1"].cx, c.n["d2"].top())],
        (0, 1),
        lab="否",
        lab_at=(c.n["d1"].cx + 8, c.n["d1"].bot() + 4),
    )
    c.poly(
        [
            (c.n["set1"].cx, c.n["set1"].bot()),
            (c.n["set1"].cx, (c.n["set1"].bot() + c.n["d2"].cy) / 2),
            (c.n["d2"].cx, (c.n["set1"].bot() + c.n["d2"].cy) / 2),
            (c.n["d2"].cx, c.n["d2"].top()),
        ],
        (0, 1),
    )
    c.add("set2", "box", lx + 250, yb2, "SetValue(nOut, d2)\nnOut ← nOut+1", opt=3)
    c.right("d2", "set2", lab="是")

    yb3 = yb2 + 110
    c.add("tinc", "box", lx, yb3, "t ← t + 1")
    c.poly(
        [(c.n["d2"].cx, c.n["d2"].bot()), (c.n["d2"].cx, c.n["tinc"].top())],
        (0, 1),
        lab="否",
        lab_at=(c.n["d2"].cx + 8, c.n["d2"].bot() + 2),
    )
    c.poly(
        [
            (c.n["set2"].cx, c.n["set2"].bot()),
            (c.n["set2"].cx, c.n["tinc"].cy),
            (c.n["tinc"].right(), c.n["tinc"].cy),
        ],
        (-1, 0),
    )
    # blue back-edge to outer diamond
    c.poly(
        [
            (c.n["tinc"].cx, c.n["tinc"].bot()),
            (c.n["tinc"].cx, c.n["tinc"].bot() + 28),
            (rail, c.n["tinc"].bot() + 28),
            (rail, c.n["dec"].cy),
            (c.n["dec"].left(), c.n["dec"].cy),
        ],
        (1, 0),
        lab="下一候选",
        lab_at=(rail + 6, c.n["tinc"].bot() + 4),
        color="#1565C0",
    )

    y = max(c.n["tinc"].bot(), c.n["dec"].bot()) + 70
    c.add("ret", "box", cx, y, "得到 out[256]\nPipeBarrier；同核衔接后续")
    c.poly(
        [(c.n["dec"].cx, c.n["dec"].bot()), (c.n["dec"].cx, c.n["ret"].top())],
        (0, 1),
        lab="否",
        lab_at=(c.n["dec"].cx + 10, c.n["dec"].bot() + 12),
    )
    y += 90
    c.add("e", "oval", cx, y, "结束")
    c.down("ret", "e")
    y = c.legend(
        [
            (1, "Host 薄输入", "只下发 ρ，无整幅 Â DataCopy H2D"),
            (2, "核内 XOF", "Shake128OneShot / Absorb+Squeeze"),
            (3, "拒绝采样写入", "d<q → SetValue；外环直到 nOut=N"),
        ],
        c.n["e"].bot() + 36,
    )
    c.save(["fig-910-o4-samplentt"], y)


# ---------------------------------------------------------------------------
# O5 — expand PackCompress into vector ops + p-loop (not one serial Pack box)
# ---------------------------------------------------------------------------
def render_o5():
    c = C(1500, 1650, "O5：AscendC 操作流（Compress 微操作 + p 循环）")
    cx, lx, rail = 400, 1020, 120
    y = 100
    c.add("s", "oval", cx, y, "开始")
    y += 70
    c.add("ready", "box", cx, y, "acc 已在 UB\n（InvNtt/Add 同核产物）", opt=1)
    c.down("s", "ready")
    y += 90
    c.add("p0", "box", cx, y, "p ← 0；dst ← cG 输出槽")
    c.down("ready", "p0")
    y += 85
    c.add("pd", "dia", cx, y, "p < K ?")
    c.down("p0", "pd")

    body = [
        ("load", "以 acc[p·N ..] 为源\n（不另 LaunchKernel）", 1),
        ("cmp", "向量压缩：\nMul/Shift/And → du-bit", 2),
        ("pack", "字节打包写入 dst\n（ByteEncode 热路径）", 2),
        ("pb", "PipeBarrier<PIPE_V>", 0),
        ("pinc", "p ← p + 1；推进 dst", 0),
    ]
    keys = c.loop_right("pd", body, lx=lx, rail=rail, back_lab="下一 p", gap=78)

    y = max(c.n[keys[-1]].bot(), c.n["pd"].bot()) + 70
    c.add("v", "box", cx, y, "v 路径：同上压缩微操作\n写 c 的 v 段", opt=2)
    c.poly(
        [(c.n["pd"].cx, c.n["pd"].bot()), (c.n["pd"].cx, c.n["v"].top())],
        (0, 1),
        lab="否",
        lab_at=(c.n["pd"].cx + 10, c.n["pd"].bot() + 10),
    )
    y += 90
    c.add("out", "box", cx, y, "c 已在 GM 输出槽\n无二次 Launch / Synchronize", opt=3)
    c.down("v", "out")
    y += 90
    c.add("e", "oval", cx, y, "结束")
    c.down("out", "e")
    y = c.legend(
        [
            (1, "同核承接", "直接用 UB 中 acc，不另开 launch"),
            (2, "压缩/打包微操作", "Mul/Shift/And + 字节写入（非「Compress函数」黑盒）"),
            (3, "一次写出", "结果落 GM；无尾段二次启动"),
        ],
        c.n["e"].bot() + 36,
    )
    c.save(["fig-910-o5-compress"], y)


# ---------------------------------------------------------------------------
# O1 — ACL control: one Launch; device loops of AscendC ops (no FwdNtt/Basemul names)
# ---------------------------------------------------------------------------
def render_o1():
    c = C(1600, 1900, "O1：ACL/AscendC 控制流（单 Launch；设备内循环——非算法函数串）")
    cx, lx, rail = 380, 1080, 100
    y = 95
    c.add("s", "oval", cx, y, "开始(Host)")
    y += 65
    c.add("prep", "box", cx, y, "准备 GM：ek/m/r 与输出槽")
    c.down("s", "prep")
    y += 75
    c.add("launch", "box", cx, y, "aclrtLaunchKernel\n(AIV-only, blockDim=1)", opt=1)
    c.down("prep", "launch")
    y += 95
    c.add("lut", "box", cx, y, "DataCopy(rt/map/γ → UB)\nPipeBarrier", opt=2)
    c.down("launch", "lut")
    y += 90
    c.add("in", "box", cx, y, "DataCopy(ekLocal,rLocal → UB)\nPipeBarrier", opt=2)
    c.down("lut", "in")
    y += 90
    c.add("ij0", "box", cx, y, "i←0；j←0")
    c.down("in", "ij0")
    y += 80
    c.add("ijd", "dia", cx, y, "还有 (i,j)\n未写完 Â？")
    c.down("ij0", "ijd")

    body_a = [
        ("seed", "拼 seed←ρ‖j‖i", 0),
        ("shake", "Shake128OneShot(xof,672)", 2),
        ("rej", "循环 SetValue(合格 d)\n直到 nOut=N", 2),
        ("acopy", "DataCopy(aG[i,j]←out)\nPipeBarrier", 2),
        ("ijinc", "推进 (i,j)", 0),
    ]
    keys_a = c.loop_right("ijd", body_a, lx=lx, rail=rail, back_lab="下一 (i,j)", gap=72)

    y = max(c.n[keys_a[-1]].bot(), c.n["ijd"].bot()) + 65
    c.add("y0", "box", cx, y, "j ← 0   （ŷ 路径）")
    c.poly(
        [(c.n["ijd"].cx, c.n["ijd"].bot()), (c.n["ijd"].cx, c.n["y0"].top())],
        (0, 1),
        lab="否",
        lab_at=(c.n["ijd"].cx + 10, c.n["ijd"].bot() + 8),
    )
    y += 75
    c.add("yd", "dia", cx, y, "j < K ?")
    c.down("y0", "yd")

    # second loop further right to avoid overlap with first loop column
    lx2 = lx
    body_y = [
        ("ydc", "DataCopy(data←r'[j])\nPipeBarrier", 2),
        ("yg", "Gather(dst←src, map[..])", 2),
        ("ybf", "Butterfly(dst, rt, stage)\n（半长 128；层间翻转）", 2),
        ("ybar", "BarrettCanonical；\nDataCopy(yHat[j]←cur)", 2),
        ("yj", "j ← j + 1", 0),
    ]
    # place this loop body starting at yd, but use a rail further left for back edge
    keys_y = c.loop_right("yd", body_y, lx=lx2, rail=rail, back_lab="下一 j", gap=72)

    y = max(c.n[keys_y[-1]].bot(), c.n["yd"].bot()) + 65
    c.add("p0", "box", cx, y, "p ← 0   （行累加）")
    c.poly(
        [(c.n["yd"].cx, c.n["yd"].bot()), (c.n["yd"].cx, c.n["p0"].top())],
        (0, 1),
        lab="否",
        lab_at=(c.n["yd"].cx + 10, c.n["yd"].bot() + 8),
    )
    y += 75
    c.add("pd", "dia", cx, y, "p < K ?")
    c.down("p0", "pd")

    body_p = [
        ("dup", "Duplicate(acc, 0)", 2),
        ("gm", "Gather(a*,b*)；Mul\nBarrettRed128；Add(acc)", 2),
        ("inv", "BarrettCanonical；\nInvNtt 内 Gather/Butterfly…", 2),
        ("pack", "DataCopy(e1)；Add；\n压缩微操作写 c[p]", 3),
        ("pinc", "p ← p + 1", 0),
    ]
    keys_p = c.loop_right("pd", body_p, lx=lx2, rail=rail, back_lab="下一 p", gap=72)

    y = max(c.n[keys_p[-1]].bot(), c.n["pd"].bot()) + 65
    c.add("v", "box", cx, y, "v 路径：同上 Gather/Mul/\nInvNtt/压缩微操作", opt=3)
    c.poly(
        [(c.n["pd"].cx, c.n["pd"].bot()), (c.n["pd"].cx, c.n["v"].top())],
        (0, 1),
        lab="否",
        lab_at=(c.n["pd"].cx + 10, c.n["pd"].bot() + 8),
    )
    y += 95
    c.add("sync", "box", cx, y, "Host: aclrtSynchronize（仅一次）", opt=3)
    c.down("v", "sync")
    y += 80
    c.add("e", "oval", cx, y, "结束")
    c.down("sync", "e")
    y = c.legend(
        [
            (1, "一次 LaunchKernel", "blockDim=1；中途不再 Launch"),
            (2, "设备内 AscendC 循环", "Shake/SetValue、Gather/Butterfly、Gather/Mul…均用菱形+回边"),
            (3, "同核打包 + 一次 Sync", "压缩微操作后才 Host Synchronize"),
        ],
        c.n["e"].bot() + 30,
    )
    c.save(["fig-910-o1-launch"], y)


# ---------------------------------------------------------------------------
# fullchip — parallel fork, not serial N instances
# ---------------------------------------------------------------------------
def render_fullchip():
    c = C(1550, 1300, "满核：并行控制流（GetBlockIdx 分支——非 N 次串行）")
    cx, lx = 450, 1100
    y = 100
    c.add("s", "oval", cx, y, "开始(Host)")
    y += 70
    c.add("prep", "box", cx, y, "为 b=0..N-1 准备 In/Out 条带")
    c.down("s", "prep")
    y += 85
    c.add("launch", "box", cx, y, "aclrtLaunchKernel(blockDim=N)", opt=1)
    c.down("prep", "launch")
    y += 95
    c.add("bid", "box", cx, y, "各 block 同时：\nbid ← GetBlockIdx()", opt=2)
    c.down("launch", "bid")
    y += 95
    c.add("chk", "dia", cx, y, "bid < N ?")
    c.down("bid", "chk")

    c.add("run", "box", lx, c.n["chk"].cy - 40, "本 block AscendC 流：\nDataCopy / PipeBarrier\nGather / Mul / SetValue…", opt=2, rw=170)
    c.add("done", "box", lx, c.n["chk"].cy + 70, "写本条带 Out[bid]", opt=2)
    mid = (c.n["chk"].right() + c.n["run"].left()) / 2
    c.poly(
        [(c.n["chk"].right(), c.n["chk"].cy), (mid, c.n["chk"].cy), (mid, c.n["run"].cy), (c.n["run"].left(), c.n["run"].cy)],
        (1, 0),
        lab="是（并行）",
        lab_at=(c.n["chk"].right() + 4, c.n["chk"].cy - 22),
    )
    c.down("run", "done")

    c.add("idle", "box", cx - 280, c.n["chk"].cy + 100, "return\n（空 block）", rw=72)
    c.poly(
        [
            (c.n["chk"].left(), c.n["chk"].cy),
            (c.n["idle"].cx, c.n["chk"].cy),
            (c.n["idle"].cx, c.n["idle"].top()),
        ],
        (0, 1),
        lab="否",
        lab_at=(c.n["idle"].cx + 8, c.n["chk"].cy - 18),
    )

    y = max(c.n["done"].bot(), c.n["idle"].bot()) + 70
    c.add("join", "box", cx, y, "Host: aclrtSynchronize（一次）", opt=3)
    c.poly(
        [
            (c.n["done"].cx, c.n["done"].bot()),
            (c.n["done"].cx, y - 36),
            (cx, y - 36),
            (cx, c.n["join"].top()),
        ],
        (0, 1),
    )
    c.poly(
        [(c.n["idle"].cx, c.n["idle"].bot()), (c.n["idle"].cx, y - 36)],
        (0, 1),
    )
    y += 80
    c.add("stat", "box", cx, y, "计 T_N；算 η、op/s", opt=3)
    c.down("join", "stat")
    y += 80
    c.add("e", "oval", cx, y, "结束")
    c.down("stat", "e")
    y = c.legend(
        [
            (1, "一次卡级 Launch", "blockDim=N，非 N 次串行 Launch"),
            (2, "按 blockIdx 并行", "GetBlockIdx；bid<N 才跑 AscendC 操作流"),
            (3, "一次 Sync + 统计", "统一 Synchronize 后算吞吐"),
        ],
        c.n["e"].bot() + 36,
    )
    c.save(["fig-910-fullchip-flow"], y)


# ---------------------------------------------------------------------------
# Cube — poly loop with SoftSync / MMAD (not serial Stage1→2→3 labels only)
# ---------------------------------------------------------------------------
def render_cube():
    c = C(1500, 1650, "Cube Tag5T：AscendC/AIC 操作流（poly 循环 + SoftSync）")
    cx, lx, rail = 400, 1020, 120
    y = 100
    c.add("s", "oval", cx, y, "开始")
    y += 70
    c.add("bid", "box", cx, y, "bid ← GetBlockIdx()\n按整 poly 划分 R_bid")
    c.down("s", "bid")
    y += 90
    c.add("f0", "box", cx, y, "f ← R_bid 起点")
    c.down("bid", "f0")
    y += 80
    c.add("fd", "dia", cx, y, "还有 poly\n∈ R_bid ?")
    c.down("f0", "fd")

    body = [
        ("x0", "x ← 0", 0),
        ("limb", "ℓ/h ← limb(v[x])\n写编码平面 E", 1),
        ("xinc", "x ← x+1；若 x<N 回写平面", 1),
        ("finc", "f ← 下一 poly", 0),
    ]
    keys = c.loop_right("fd", body, lx=lx, rail=rail, back_lab="下一 poly", gap=78)

    y = max(c.n[keys[-1]].bot(), c.n["fd"].bot()) + 70
    c.add("sy1", "box", cx, y, "SoftSync（等全部 AIV Stage1）", opt=2)
    c.poly(
        [(c.n["fd"].cx, c.n["fd"].bot()), (c.n["fd"].cx, c.n["sy1"].top())],
        (0, 1),
        lab="否",
        lab_at=(c.n["fd"].cx + 10, c.n["fd"].bot() + 10),
    )
    y += 85
    c.add("mm", "box", cx, y, "AIC: MMAD(E, M0)\nAIC: MMAD(E, M1)", opt=3)
    c.down("sy1", "mm")
    y += 95
    c.add("sy2", "box", cx, y, "SoftSync（等 AIC）\nAIV pack 平面", opt=2)
    c.down("mm", "sy2")
    y += 95
    c.add("g0", "dia", cx, y, "还有 poly\n待 merge？")
    c.down("sy2", "g0")

    c.add("merge", "box", lx, c.n["g0"].cy - 30, "merge(C0,C1)\nRouteA_mod(x)", opt=1)
    c.add("ginc", "box", lx, c.n["g0"].cy + 55, "下一 poly")
    mid = (c.n["g0"].right() + c.n["merge"].left()) / 2
    c.poly(
        [(c.n["g0"].right(), c.n["g0"].cy), (mid, c.n["g0"].cy), (mid, c.n["merge"].cy), (c.n["merge"].left(), c.n["merge"].cy)],
        (1, 0),
        lab="是",
        lab_at=(c.n["g0"].right() + 6, c.n["g0"].cy - 18),
    )
    c.down("merge", "ginc")
    c.poly(
        [
            (c.n["ginc"].cx, c.n["ginc"].bot()),
            (c.n["ginc"].cx, c.n["ginc"].bot() + 22),
            (rail, c.n["ginc"].bot() + 22),
            (rail, c.n["g0"].cy),
            (c.n["g0"].left(), c.n["g0"].cy),
        ],
        (1, 0),
        lab="回判",
        lab_at=(rail + 6, c.n["ginc"].bot() + 2),
        color="#1565C0",
    )

    y = max(c.n["ginc"].bot(), c.n["g0"].bot()) + 70
    c.add("e", "oval", cx, y, "结束")
    c.poly(
        [(c.n["g0"].cx, c.n["g0"].bot()), (c.n["g0"].cx, c.n["e"].top())],
        (0, 1),
        lab="否",
        lab_at=(c.n["g0"].cx + 10, c.n["g0"].bot() + 8),
    )
    y = c.legend(
        [
            (1, "AIV limb/merge", "Stage1 编码循环；Stage3 merge+mod"),
            (2, "SoftSync", "AIV↔AIC 阶段屏障"),
            (3, "AIC MMAD", "Stage2 两次 int8 矩阵乘"),
        ],
        c.n["e"].bot() + 36,
    )
    c.save(["fig-910-cube-flow"], y)


# ---------------------------------------------------------------------------
# e2e — MUST NOT be a serial chain: show nested loop diamonds on one spine
# ---------------------------------------------------------------------------
def render_e2e():
    c = C(1500, 1600, "单核 AIV 全链：嵌套循环脊（每次菱形展开见 O2–O5）")
    cx, lx, rail = 420, 1020, 120
    y = 100
    c.add("s", "oval", cx, y, "开始")
    y += 65
    c.add("l", "box", cx, y, "aclrtLaunchKernel ×1", opt=1)
    c.down("s", "l")
    y += 80
    c.add("a", "box", cx, y, "DataCopy 输入/LUT\nPipeBarrier", opt=2)
    c.down("l", "a")
    y += 90
    c.add("d1", "dia", cx, y, "Â 格点\n未采完？")
    c.down("a", "d1")
    body1 = [
        ("b1", "Shake128 / SetValue\nDataCopy（见 O4）", 2),
        ("b1i", "推进 (i,j)", 0),
    ]
    k1 = c.loop_right("d1", body1, lx=lx, rail=rail, back_lab="回判", gap=78)

    y = max(c.n[k1[-1]].bot(), c.n["d1"].bot()) + 60
    c.add("d2", "dia", cx, y, "ŷ 分量\n未变换完？")
    c.poly(
        [(c.n["d1"].cx, c.n["d1"].bot()), (c.n["d1"].cx, c.n["d2"].top())],
        (0, 1),
        lab="否",
        lab_at=(c.n["d1"].cx + 10, c.n["d1"].bot() + 8),
    )
    body2 = [
        ("b2", "Gather / Butterfly\nuseSpare（见 O2）", 2),
        ("b2i", "推进 j", 0),
    ]
    k2 = c.loop_right("d2", body2, lx=lx, rail=rail, back_lab="回判", gap=78)

    y = max(c.n[k2[-1]].bot(), c.n["d2"].bot()) + 60
    c.add("d3", "dia", cx, y, "行 p\n未累加完？")
    c.poly(
        [(c.n["d2"].cx, c.n["d2"].bot()), (c.n["d2"].cx, c.n["d3"].top())],
        (0, 1),
        lab="否",
        lab_at=(c.n["d2"].cx + 10, c.n["d2"].bot() + 8),
    )
    body3 = [
        ("b3", "Gather/Mul/Add(acc)\nInvNtt（见 O3）", 2),
        ("b3p", "压缩微操作写 c[p]\n（见 O5）", 3),
        ("b3i", "推进 p", 0),
    ]
    k3 = c.loop_right("d3", body3, lx=lx, rail=rail, back_lab="回判", gap=78)

    y = max(c.n[k3[-1]].bot(), c.n["d3"].bot()) + 60
    c.add("f", "box", cx, y, "aclrtSynchronize ×1", opt=3)
    c.poly(
        [(c.n["d3"].cx, c.n["d3"].bot()), (c.n["d3"].cx, c.n["f"].top())],
        (0, 1),
        lab="否",
        lab_at=(c.n["d3"].cx + 10, c.n["d3"].bot() + 8),
    )
    y += 80
    c.add("g", "oval", cx, y, "结束")
    c.down("f", "g")
    y = c.legend(
        [
            (1, "单次 Launch", "全链只启动一次"),
            (2, "设备内循环脊", "每个菱形对应 O2–O4 展开的 AscendC 操作环"),
            (3, "同核收尾+一次 Sync", "压缩后才 Synchronize"),
        ],
        c.n["g"].bot() + 30,
    )
    c.save(["fig-910-aiv-e2e"], y)


if __name__ == "__main__":
    render_o2()
    render_o1()
    render_o3()
    render_o4()
    render_o5()
    render_fullchip()
    render_cube()
    render_e2e()
