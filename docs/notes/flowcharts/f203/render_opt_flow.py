#!/usr/bin/env python3
"""910B3 opt flowcharts: AscendC-level ops + real control-flow (loops/branches)."""
from __future__ import annotations

from dataclasses import dataclass
from pathlib import Path
from typing import Dict, Iterable, Optional, Sequence, Tuple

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
            rw = max(70, tw // 2 + 22)
        if rh is None:
            rh = 20 if "\n" not in text else 28
            if kind == "dia":
                rh = max(32, rh)
                rw = max(70, rw)
            if kind == "oval":
                rw, rh = 44, 20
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
            self.d.polygon(pts, fill="#FFF", outline="#000")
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
            [(x, y), (x - 9 * ux + 4 * px, y - 9 * uy + 4 * py), (x - 9 * ux - 4 * px, y - 9 * uy - 4 * py)],
            fill="#111",
        )

    def down(self, a, b, lab=None):
        a, b = self.n[a], self.n[b]
        self.d.line([(a.cx, a.bot()), (a.cx, b.top())], fill="#111", width=3)
        self.tip(a.cx, b.top(), 0, 1)
        if lab:
            self.d.text((a.cx + 6, (a.bot() + b.top()) / 2 - 7), lab, fill="#333", font=FN)

    def right(self, a, b, lab=None):
        a, b = self.n[a], self.n[b]
        y = a.cy
        self.d.line([(a.right(), y), (b.left(), y)], fill="#111", width=3)
        self.tip(b.left(), y, 1, 0)
        if lab:
            w, _ = ts(self.d, lab, FN)
            self.d.text(((a.right() + b.left()) / 2 - w / 2, y - 18), lab, fill="#333", font=FN)

    def poly(self, pts, tip_dir, lab=None, lab_at=None):
        for p, q in zip(pts, pts[1:]):
            self.d.line([p, q], fill="#111", width=3)
        self.tip(pts[-1][0], pts[-1][1], tip_dir[0], tip_dir[1])
        if lab:
            x, y = lab_at or pts[len(pts) // 2]
            self.d.text((x, y), lab, fill="#333", font=FN)

    def chain(self, *keys):
        for a, b in zip(keys, keys[1:]):
            self.down(a, b)

    def legend(self, rows, y0):
        h = 44 + 38 * len(rows) + 28
        self.d.rectangle([36, y0, self.W - 36, y0 + h], outline="#90A4AE", width=2)
        self.d.text((50, y0 + 10), "落点编号=读图先后；节点=AscendC/ACL 级操作（含回边循环）", fill="#000", font=FB)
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


def render_o3():
    """BasemulAdd AscendC ops + j-loop + InvNtt; ŷ stays in UB."""
    c = C(1400, 1680, "O3：AscendC 操作流（UB 驻留内积 → InvNtt）")
    cx, lx = 420, 980
    y = 100
    c.add("s", "oval", cx, y, "开始")
    y += 70
    c.add("keep", "box", cx, y, "ŷ 已在 UB LocalTensor\n（不 DataCopy→GM）", opt=1)
    c.down("s", "keep")
    y += 85
    c.add("dup", "box", cx, y, "Duplicate(acc, 0, N)", opt=1)
    c.down("keep", "dup")
    y += 70
    c.add("pb0", "box", cx, y, "PipeBarrier<PIPE_V>")
    c.down("dup", "pb0")
    y += 70
    c.add("j0", "box", cx, y, "j ← 0")
    c.down("pb0", "j0")
    y += 80
    c.add("jd", "dia", cx, y, "j < K ?")
    c.down("j0", "jd")

    # yes branch right: body
    c.add("dc1", "box", lx, c.n["jd"].cy - 110, "DataCopy(data, Â[..])\nDataCopy(tmp, ŷ[j])", opt=1)
    c.add("pb1", "box", lx, c.n["jd"].cy - 35, "PipeBarrier<PIPE_ALL>")
    c.add("g0", "box", lx, c.n["jd"].cy + 40, "Gather(a0/a1/b0/b1)", opt=2)
    c.add("mul", "box", lx, c.n["jd"].cy + 110, "Mul + BarrettRed128\n(+γ 项 / Add 拼 c0,c1)", opt=2)
    c.add("pack", "box", lx, c.n["jd"].cy + 185, "DataCopy→spare;\nGather(pack); Add(acc,f)", opt=2)
    c.add("pb2", "box", lx, c.n["jd"].cy + 255, "PipeBarrier<PIPE_V>")
    c.add("jinc", "box", lx, c.n["jd"].cy + 320, "j ← j + 1")

    mid = (c.n["jd"].right() + c.n["dc1"].left()) / 2
    c.poly(
        [(c.n["jd"].right(), c.n["jd"].cy), (mid, c.n["jd"].cy), (mid, c.n["dc1"].cy), (c.n["dc1"].left(), c.n["dc1"].cy)],
        (1, 0),
        lab="是",
        lab_at=(c.n["jd"].right() + 8, c.n["jd"].cy - 18),
    )
    c.chain("dc1", "pb1", "g0", "mul", "pack", "pb2", "jinc")
    # loop back to diamond
    rail = 140
    c.poly(
        [
            (c.n["jinc"].cx, c.n["jinc"].bot()),
            (c.n["jinc"].cx, c.n["jinc"].bot() + 24),
            (rail, c.n["jinc"].bot() + 24),
            (rail, c.n["jd"].cy),
            (c.n["jd"].left(), c.n["jd"].cy),
        ],
        (1, 0),
        lab="下一 j",
        lab_at=(rail + 8, c.n["jinc"].bot() + 4),
    )

    # no: continue
    y = c.n["jd"].cy + 100
    c.add("bar", "box", cx, y, "BarrettCanonical(acc)")
    c.down("jd", "bar", lab="否")
    y += 75
    c.add("inv", "box", cx, y, "InvNtt(acc, spare, irt, imap)\n（仍在 UB / 同核）", opt=3)
    c.down("bar", "inv")
    y += 85
    c.add("e1", "box", cx, y, "DataCopy(tmp,e1); Add(acc,tmp);\nBarrettCanonical(acc)")
    c.down("inv", "e1")
    y += 85
    c.add("end", "oval", cx, y, "结束")
    c.down("e1", "end")
    y = c.legend(
        [
            (1, "权威态留 UB", "ŷ/acc 不 DataCopy→GM；Duplicate(acc,0)"),
            (2, "paired 向量 basemul", "Gather→Mul/BarrettRed→打包 Add(acc)"),
            (3, "同核 InvNtt", "内积后直接 InvNtt，无 GM 中转"),
        ],
        c.n["end"].bot() + 36,
    )
    c.save(["fig-910-o3-ub"], y)


def render_o4():
    c = C(1380, 1500, "O4：AscendC/设备侧 SampleNTT 操作流")
    cx, lx = 400, 980
    y = 100
    c.add("s", "oval", cx, y, "开始")
    y += 70
    c.add("host", "box", cx, y, "Host 仅下发 ρ 等短字节\n（无整幅 Â H2D）", opt=1)
    c.down("s", "host")
    y += 85
    c.add("seed", "box", cx, y, "拼 seed←ρ‖j‖i")
    c.down("host", "seed")
    y += 75
    c.add("shake", "box", cx, y, "Shake128OneShot(xof,672,seed)\n或 Init/Absorb/Finalize/Squeeze", opt=2)
    c.down("seed", "shake")
    y += 85
    c.add("init", "box", cx, y, "nOut ← 0；t ← 0")
    c.down("shake", "init")
    y += 80
    c.add("dec", "dia", cx, y, "nOut<N 且\nt<CAND ?")
    c.down("init", "dec")

    c.add("parse", "box", lx, c.n["dec"].cy - 90, "取 xof[3t..]\n算 d1,d2", opt=3)
    c.add("d1", "dia", lx, c.n["dec"].cy + 10, "d1 < q ?")
    c.add("set1", "box", lx + 200, c.n["dec"].cy + 10, "SetValue(nOut,d1)\nnOut++", opt=3, rw=90)
    c.add("d2", "dia", lx, c.n["dec"].cy + 120, "d2 < q 且\nnOut<N ?")
    c.add("set2", "box", lx + 200, c.n["dec"].cy + 120, "SetValue(nOut,d2)\nnOut++", opt=3, rw=90)
    c.add("tinc", "box", lx, c.n["dec"].cy + 230, "t ← t + 1")

    mid = (c.n["dec"].right() + c.n["parse"].left()) / 2
    c.poly(
        [(c.n["dec"].right(), c.n["dec"].cy), (mid, c.n["dec"].cy), (mid, c.n["parse"].cy), (c.n["parse"].left(), c.n["parse"].cy)],
        (1, 0),
        lab="是",
        lab_at=(c.n["dec"].right() + 6, c.n["dec"].cy - 16),
    )
    c.down("parse", "d1")
    c.right("d1", "set1", lab="是")
    # no from d1 joins to d2
    c.poly(
        [(c.n["d1"].cx, c.n["d1"].bot()), (c.n["d1"].cx, c.n["d2"].top())],
        (0, 1),
        lab="否",
        lab_at=(c.n["d1"].cx + 6, c.n["d1"].bot() + 4),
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
    c.right("d2", "set2", lab="是")
    c.poly(
        [(c.n["d2"].cx, c.n["d2"].bot()), (c.n["d2"].cx, c.n["tinc"].top())],
        (0, 1),
        lab="否",
        lab_at=(c.n["d2"].cx + 6, c.n["d2"].bot() + 2),
    )
    c.poly(
        [
            (c.n["set2"].cx, c.n["set2"].bot()),
            (c.n["set2"].cx, c.n["tinc"].cy),
            (c.n["tinc"].right(), c.n["tinc"].cy),
        ],
        (-1, 0),
    )
    rail = 120
    c.poly(
        [
            (c.n["tinc"].cx, c.n["tinc"].bot()),
            (c.n["tinc"].cx, c.n["tinc"].bot() + 22),
            (rail, c.n["tinc"].bot() + 22),
            (rail, c.n["dec"].cy),
            (c.n["dec"].left(), c.n["dec"].cy),
        ],
        (1, 0),
        lab="下一候选",
        lab_at=(rail + 6, c.n["tinc"].bot() + 2),
    )

    y = c.n["dec"].cy + 120
    c.add("ret", "box", cx, y, "得到 out[256]；同核衔接后续")
    c.down("dec", "ret", lab="否")
    y += 80
    c.add("e", "oval", cx, y, "结束")
    c.down("ret", "e")
    y = c.legend(
        [
            (1, "Host 薄输入", "只下发 ρ，无整幅 Â DataCopy H2D"),
            (2, "核内 XOF", "Shake128OneShot / Absorb+Squeeze"),
            (3, "拒绝采样写入", "d<q 则 SetValue；循环直到满 N"),
        ],
        c.n["e"].bot() + 36,
    )
    c.save(["fig-910-o4-samplentt"], y)


def render_o5():
    """Per-poly compress path with p-loop — AscendC ops from aiv_encrypt."""
    c = C(1400, 1580, "O5：AscendC 操作流（同核 Compress/打包）")
    cx, lx = 400, 1000
    y = 100
    c.add("s", "oval", cx, y, "开始")
    y += 70
    c.add("ready", "box", cx, y, "承接同核：InvNtt/Add\n后的 acc 仍在 UB", opt=1)
    c.down("s", "ready")
    y += 85
    c.add("p0", "box", cx, y, "p ← 0   （u 路径）")
    c.down("ready", "p0")
    y += 80
    c.add("pd", "dia", cx, y, "p < K ?")
    c.down("p0", "pd")

    c.add("body", "box", lx, c.n["pd"].cy - 40, "PackCompressU(cG,p,acc,…)\n（内含向量压缩+ByteEncode）", opt=2)
    c.add("pinc", "box", lx, c.n["pd"].cy + 55, "p ← p + 1")
    mid = (c.n["pd"].right() + c.n["body"].left()) / 2
    c.poly(
        [(c.n["pd"].right(), c.n["pd"].cy), (mid, c.n["pd"].cy), (mid, c.n["body"].cy), (c.n["body"].left(), c.n["body"].cy)],
        (1, 0),
        lab="是",
        lab_at=(c.n["pd"].right() + 6, c.n["pd"].cy - 16),
    )
    c.down("body", "pinc")
    rail = 130
    c.poly(
        [
            (c.n["pinc"].cx, c.n["pinc"].bot()),
            (c.n["pinc"].cx, c.n["pinc"].bot() + 20),
            (rail, c.n["pinc"].bot() + 20),
            (rail, c.n["pd"].cy),
            (c.n["pd"].left(), c.n["pd"].cy),
        ],
        (1, 0),
        lab="下一 p",
        lab_at=(rail + 6, c.n["pinc"].bot() + 2),
    )

    y = c.n["pd"].cy + 100
    c.add("vpath", "box", cx, y, "v 路径：PackCompressV(cG,acc,…)", opt=2)
    c.down("pd", "vpath", lab="否")
    y += 80
    c.add("pb", "box", cx, y, "PipeBarrier<PIPE_ALL>")
    c.down("vpath", "pb")
    y += 75
    c.add("out", "box", cx, y, "c 已在 GM 输出槽\n（无二次 Launch/Synchronize）", opt=3)
    c.down("pb", "out")
    y += 85
    c.add("e", "oval", cx, y, "结束")
    c.down("out", "e")
    y = c.legend(
        [
            (1, "同核承接", "直接使用 UB 中 acc，不另开 launch"),
            (2, "压缩编码 API", "PackCompressU/V（向量压缩+打包）"),
            (3, "一次写出", "结果落 GM 输出槽，无尾段二次启动"),
        ],
        c.n["e"].bot() + 36,
    )
    c.save(["fig-910-o5-compress"], y)


def render_o1():
    """O1 = control/scheduling at ACL + device PipeBarrier/DataCopy; loops explicit."""
    c = C(1500, 1700, "O1：ACL/AscendC 控制流（单 launch 全链，无中途 Host sync）")
    cx, lx = 380, 1050
    y = 95
    c.add("s", "oval", cx, y, "开始(Host)")
    y += 65
    c.add("prep", "box", cx, y, "准备 GM：ek/m/r 与输出槽")
    c.down("s", "prep")
    y += 75
    c.add("launch", "box", cx, y, "aclrtLaunchKernel\n(AIV-only, blockDim=1)", opt=1)
    c.down("prep", "launch")
    y += 90
    c.add("lut", "box", cx, y, "DataCopy(rt/map/γ,… GM→UB)\nPipeBarrier", opt=2)
    c.down("launch", "lut")
    y += 85
    c.add("in", "box", cx, y, "DataCopy(ekLocal,rLocal)\nPipeBarrier", opt=2)
    c.down("lut", "in")
    y += 85
    c.add("i0", "box", cx, y, "i←0；j←0  （填 Â 循环入口）")
    c.down("in", "i0")
    y += 80
    c.add("ijd", "dia", cx, y, "尚有 (i,j)\n未采样？")
    c.down("i0", "ijd")

    c.add("samp", "box", lx, c.n["ijd"].cy - 50, "Shake128OneShot + SetValue…\nDataCopy(aG[…], data)\nPipeBarrier", opt=2)
    c.add("ijinc", "box", lx, c.n["ijd"].cy + 50, "推进 (i,j)")
    mid = (c.n["ijd"].right() + c.n["samp"].left()) / 2
    c.poly(
        [(c.n["ijd"].right(), c.n["ijd"].cy), (mid, c.n["ijd"].cy), (mid, c.n["samp"].cy), (c.n["samp"].left(), c.n["samp"].cy)],
        (1, 0),
        lab="是",
        lab_at=(c.n["ijd"].right() + 6, c.n["ijd"].cy - 16),
    )
    c.down("samp", "ijinc")
    rail = 110
    c.poly(
        [
            (c.n["ijinc"].cx, c.n["ijinc"].bot()),
            (c.n["ijinc"].cx, c.n["ijinc"].bot() + 18),
            (rail, c.n["ijinc"].bot() + 18),
            (rail, c.n["ijd"].cy),
            (c.n["ijd"].left(), c.n["ijd"].cy),
        ],
        (1, 0),
        lab="下一 (i,j)",
        lab_at=(rail + 4, c.n["ijinc"].bot() + 0),
    )

    y = c.n["ijd"].cy + 110
    c.add("yntt", "box", cx, y, "对 j：DataCopy→FwdNtt 内\nGather/Butterfly…→DataCopy(yHat)\nPipeBarrier（见 O2 图）", opt=2)
    c.down("ijd", "yntt", lab="否")
    y += 100
    c.add("pd", "dia", cx, y, "行 p 未做完？")
    c.down("yntt", "pd")

    c.add("row", "box", lx, c.n["pd"].cy - 70, "Duplicate(acc,0)\nfor j: DataCopy; BasemulAdd内\nGather/Mul…; PipeBarrier", opt=2)
    c.add("row2", "box", lx, c.n["pd"].cy + 30, "BarrettCanonical; InvNtt;\nDataCopy e1; Add; PackCompressU", opt=3)
    c.add("pinc", "box", lx, c.n["pd"].cy + 120, "p ← p + 1")
    mid2 = (c.n["pd"].right() + c.n["row"].left()) / 2
    c.poly(
        [(c.n["pd"].right(), c.n["pd"].cy), (mid2, c.n["pd"].cy), (mid2, c.n["row"].cy), (c.n["row"].left(), c.n["row"].cy)],
        (1, 0),
        lab="是",
        lab_at=(c.n["pd"].right() + 6, c.n["pd"].cy - 16),
    )
    c.down("row", "row2")
    c.down("row2", "pinc")
    c.poly(
        [
            (c.n["pinc"].cx, c.n["pinc"].bot()),
            (c.n["pinc"].cx, c.n["pinc"].bot() + 18),
            (rail, c.n["pinc"].bot() + 18),
            (rail, c.n["pd"].cy),
            (c.n["pd"].left(), c.n["pd"].cy),
        ],
        (1, 0),
        lab="下一 p",
        lab_at=(rail + 4, c.n["pinc"].bot() + 0),
    )

    y = c.n["pd"].cy + 120
    c.add("v", "box", cx, y, "v 路径：同上 DataCopy/\nBasemulAdd/InvNtt/PackCompressV", opt=3)
    c.down("pd", "v", lab="否")
    y += 95
    c.add("sync", "box", cx, y, "Host: aclrtSynchronize（一次）", opt=3)
    c.down("v", "sync")
    y += 80
    c.add("e", "oval", cx, y, "结束")
    c.down("sync", "e")
    y = c.legend(
        [
            (1, "一次 LaunchKernel", "blockDim=1；中途不再 Launch"),
            (2, "设备内 DataCopy/Barrier 衔接", "阶段间 PipeBarrier，不回 Host sync"),
            (3, "同核打包 + 一次 Synchronize", "PackCompress* 后才 Host sync"),
        ],
        c.n["e"].bot() + 30,
    )
    c.save(["fig-910-o1-launch"], y)


def render_fullchip():
    c = C(1500, 1200, "满核：ACL/AscendC 控制流（blockDim=N 并行实例）")
    cx, lx = 420, 1050
    y = 100
    c.add("s", "oval", cx, y, "开始(Host)")
    y += 70
    c.add("prep", "box", cx, y, "为 b=0..N-1 准备 In/Out 条带")
    c.down("s", "prep")
    y += 80
    c.add("launch", "box", cx, y, "aclrtLaunchKernel\n(blockDim=N)", opt=1)
    c.down("prep", "launch")
    y += 95
    # fork annotation
    c.add("bid", "box", cx, y, "各 block 并行：\nbid ← GetBlockIdx()", opt=2)
    c.down("launch", "bid")
    y += 90
    c.add("chk", "dia", cx, y, "bid < N ?")
    c.down("bid", "chk")

    c.add("run", "box", lx, c.n["chk"].cy, "本 block：DataCopy/PipeBarrier/\nGather/Mul…（同单实例核）", opt=2, rw=160)
    mid = (c.n["chk"].right() + c.n["run"].left()) / 2
    c.poly(
        [(c.n["chk"].right(), c.n["chk"].cy), (c.n["run"].left(), c.n["chk"].cy)],
        (1, 0),
        lab="是",
        lab_at=(c.n["chk"].right() + 8, c.n["chk"].cy - 18),
    )
    c.add("idle", "box", cx - 260, c.n["chk"].cy + 90, "return\n（空 block）", rw=70)
    c.poly(
        [(c.n["chk"].cx, c.n["chk"].bot()), (c.n["chk"].cx, c.n["idle"].cy), (c.n["idle"].right(), c.n["idle"].cy)],
        (-1, 0),
        lab="否",
        lab_at=(c.n["chk"].cx + 8, c.n["chk"].bot() + 8),
    )

    y = c.n["chk"].cy + 160
    c.add("join", "box", cx, y, "Host: aclrtSynchronize", opt=3)
    # join from run and from idle conceptually
    c.poly(
        [
            (c.n["run"].cx, c.n["run"].bot()),
            (c.n["run"].cx, y - 40),
            (cx, y - 40),
            (cx, c.n["join"].top()),
        ],
        (0, 1),
    )
    c.poly(
        [
            (c.n["idle"].cx, c.n["idle"].bot()),
            (c.n["idle"].cx, y - 40),
        ],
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
            (1, "一次卡级 Launch", "blockDim=N，非 N 次 Launch"),
            (2, "按 blockIdx 分实例", "GetBlockIdx；bid<N 才跑完整核内操作流"),
            (3, "一次 Sync + 统计", "统一 Synchronize 后算吞吐"),
        ],
        c.n["e"].bot() + 36,
    )
    c.save(["fig-910-fullchip-flow"], y)


def render_cube():
    c = C(1400, 1500, "Cube Tag5T：AscendC/AIC 操作流（含 SoftSync）")
    cx, lx = 420, 1000
    y = 100
    c.add("s", "oval", cx, y, "开始")
    y += 70
    c.add("bid", "box", cx, y, "bid ← GetBlockIdx()\n按整 poly 划分 R_bid")
    c.down("s", "bid")
    y += 85
    c.add("f0", "box", cx, y, "f 遍历 ← R_bid")
    c.down("bid", "f0")
    y += 80
    c.add("fd", "dia", cx, y, "还有 poly？")
    c.down("f0", "fd")

    c.add("enc", "box", lx, c.n["fd"].cy - 40, "对 x=0..N-1：\nℓ/h←limb(v)；写编码平面", opt=1)
    c.add("finc", "box", lx, c.n["fd"].cy + 50, "下一 poly")
    mid = (c.n["fd"].right() + c.n["enc"].left()) / 2
    c.poly(
        [(c.n["fd"].right(), c.n["fd"].cy), (mid, c.n["fd"].cy), (mid, c.n["enc"].cy), (c.n["enc"].left(), c.n["enc"].cy)],
        (1, 0),
        lab="是",
        lab_at=(c.n["fd"].right() + 6, c.n["fd"].cy - 16),
    )
    c.down("enc", "finc")
    rail = 120
    c.poly(
        [
            (c.n["finc"].cx, c.n["finc"].bot()),
            (c.n["finc"].cx, c.n["finc"].bot() + 18),
            (rail, c.n["finc"].bot() + 18),
            (rail, c.n["fd"].cy),
            (c.n["fd"].left(), c.n["fd"].cy),
        ],
        (1, 0),
        lab="回判",
        lab_at=(rail + 4, c.n["finc"].bot() + 0),
    )

    y = c.n["fd"].cy + 110
    c.add("sy1", "box", cx, y, "SoftSync（等全部 AIV Stage1）", opt=2)
    c.down("fd", "sy1", lab="否")
    y += 80
    c.add("mm", "box", cx, y, "AIC: MMAD(E,M0); MMAD(E,M1)", opt=3)
    c.down("sy1", "mm")
    y += 80
    c.add("sy2", "box", cx, y, "SoftSync（等 AIC）\nAIV pack 平面", opt=2)
    c.down("mm", "sy2")
    y += 90
    c.add("g0", "box", cx, y, "对每 poly / x：\nmerge(C0,C1); RouteA_mod", opt=1)
    c.down("sy2", "g0")
    y += 90
    c.add("e", "oval", cx, y, "结束")
    c.down("g0", "e")
    y = c.legend(
        [
            (1, "AIV limb/merge", "Stage1 编码循环；Stage3 merge+mod"),
            (2, "SoftSync", "AIV↔AIC 阶段屏障"),
            (3, "AIC MMAD", "Stage2 两次 int8 矩阵乘"),
        ],
        c.n["e"].bot() + 36,
    )
    c.save(["fig-910-cube-flow"], y)


def render_e2e():
    """Overview still needed but should not pretend algo names are AscendC — show control spine."""
    c = C(1300, 1100, "单核 AIV 全链控制脊（一次 Launch；阶段间仅 PipeBarrier）")
    cx = 650
    y = 100
    steps = [
        ("s", "oval", "开始"),
        ("l", "box", "aclrtLaunchKernel×1", 1),
        ("a", "box", "DataCopy 输入/LUT + Barrier", 2),
        ("b", "box", "采样环：Shake/SetValue/DataCopy\n（展开见 O4）", 2),
        ("c", "box", "NTT 环：Gather/Butterfly…\n（展开见 O2）", 2),
        ("d", "box", "内积环：Gather/Mul…+InvNtt\n（展开见 O3）", 2),
        ("e", "box", "打包环：PackCompress*\n（展开见 O5）", 3),
        ("f", "box", "aclrtSynchronize×1", 3),
        ("g", "oval", "结束"),
    ]
    keys = []
    for i, item in enumerate(steps):
        key, kind, text = item[0], item[1], item[2]
        opt = item[3] if len(item) > 3 else 0
        c.add(key, kind, cx, y, text, opt=opt)
        keys.append(key)
        y += 95 if kind != "oval" else 70
    for a, b in zip(keys, keys[1:]):
        c.down(a, b)
    y = c.legend(
        [
            (1, "单次 Launch", "全链只启动一次"),
            (2, "设备内衔接", "阶段间 DataCopy/PipeBarrier，不回 Host"),
            (3, "同核收尾+一次 Sync", "打包后才 Synchronize"),
        ],
        c.n["g"].bot() + 30,
    )
    c.save(["fig-910-aiv-e2e"], y)


if __name__ == "__main__":
    render_o1()
    render_o3()
    render_o4()
    render_o5()
    render_fullchip()
    render_cube()
    render_e2e()
