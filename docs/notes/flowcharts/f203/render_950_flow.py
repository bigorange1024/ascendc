#!/usr/bin/env python3
"""Ascend950 batch-opt figures — structure, not serial diaries.

Layout rules (from user feedback on 910 O* figures):
- Draw optimization structure: parallelism, branches, data residency
- No tall vertical step-chains when loop/parallel/residency exists
- Diamond on spine + RIGHT column for loop body + left back-edge
- Parallel work = side-by-side lanes, not stacked arrows
- Roomy gaps (~EDGE), English labels for ops
"""
from __future__ import annotations

from pathlib import Path
from typing import Dict, List, Tuple

from PIL import Image, ImageDraw, ImageFont

OUT = Path(__file__).resolve().parent
ART = Path("/opt/cursor/artifacts")
EDGE = 100

OPT = {
    1: ("#FFF8E1", "#F9A825"),
    2: ("#E8F5E9", "#2E7D32"),
    3: ("#E3F2FD", "#1565C0"),
    4: ("#F3E5F5", "#7B1FA2"),
    0: ("#ECEFF1", "#546E7A"),
}


def font(sz: int):
    for p in (
        "/usr/share/fonts/truetype/wqy/wqy-microhei.ttc",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
    ):
        try:
            return ImageFont.truetype(p, sz)
        except Exception:
            pass
    return ImageFont.load_default()


FB, FS, FN, FM = font(26), font(20), font(16), font(18)


def ts(d, t, f):
    b = d.textbbox((0, 0), t, font=f)
    return b[2] - b[0], b[3] - b[1]


class C:
    def __init__(self, w, h, title):
        self.W, self.H = w, h
        self.im = Image.new("RGB", (w, h), "#FFFFFF")
        self.d = ImageDraw.Draw(self.im)
        self.d.rectangle([0, 0, w, 56], fill="#0D47A1")
        self.d.text((EDGE // 2, 12), title, fill="#FFF", font=FB)
        self.n: Dict[str, Tuple[float, float, float, float]] = {}

    def _fill(self, opt):
        return OPT.get(opt, OPT[0])

    def box(self, key, x, y, w, h, text, opt=0):
        fill, border = self._fill(opt)
        self.d.rounded_rectangle([x, y, x + w, y + h], radius=14, fill=fill, outline=border, width=3)
        if opt:
            self.d.ellipse([x + 8, y + 8, x + 36, y + 36], fill=border)
            tw, th = ts(self.d, str(opt), FN)
            self.d.text((x + 22 - tw / 2, y + 22 - th / 2), str(opt), fill="#FFF", font=FN)
        self._ctext(x, y, w, h, text, FS)
        self.n[key] = (x, y, w, h)

    def diamond(self, key, cx, cy, rw, rh, text, opt=0):
        fill, border = self._fill(opt)
        pts = [(cx, cy - rh), (cx + rw, cy), (cx, cy + rh), (cx - rw, cy)]
        self.d.polygon(pts, fill=fill, outline=border)
        self.d.line(pts + [pts[0]], fill=border, width=3)
        self._ctext(cx - rw, cy - rh, 2 * rw, 2 * rh, text, FM)
        self.n[key] = (cx - rw, cy - rh, 2 * rw, 2 * rh)

    def _ctext(self, x, y, w, h, text, f):
        lines = text.split("\n")
        sizes = [ts(self.d, ln, f) for ln in lines]
        th = sum(s[1] for s in sizes) + 4 * max(0, len(lines) - 1)
        yy = y + (h - th) / 2
        for ln, (lw, lh) in zip(lines, sizes):
            self.d.text((x + (w - lw) / 2, yy), ln, fill="#111", font=f)
            yy += lh + 4

    def band(self, x, y, w, h, title, fill="#FAFAFA", border="#90A4AE"):
        self.d.rounded_rectangle([x, y, x + w, y + h], radius=16, fill=fill, outline=border, width=2)
        tw, th = ts(self.d, title, FM)
        self.d.rectangle([x + 16, y - 14, x + 28 + tw, y + 14], fill="#FFF", outline=border, width=2)
        self.d.text((x + 22, y - 10), title, fill="#37474F", font=FM)

    def arrow_down(self, x0, y0, x1, y1, label=""):
        self.d.line([(x0, y0), (x1, y1)], fill="#37474F", width=3)
        self.d.polygon([(x1, y1), (x1 - 8, y1 - 14), (x1 + 8, y1 - 14)], fill="#37474F")
        if label:
            lw, lh = ts(self.d, label, FN)
            self.d.text((x1 + 12, (y0 + y1) / 2 - lh / 2), label, fill="#546E7A", font=FN)

    def arrow_right(self, x0, y0, x1, y1, label=""):
        self.d.line([(x0, y0), (x1, y1)], fill="#37474F", width=3)
        self.d.polygon([(x1, y1), (x1 - 14, y1 - 8), (x1 - 14, y1 + 8)], fill="#37474F")
        if label:
            lw, lh = ts(self.d, label, FN)
            self.d.text(((x0 + x1) / 2 - lw / 2, y0 - lh - 6), label, fill="#546E7A", font=FN)

    def back_left(self, x_top, y_top, x_bot, y_bot, x_rail, label=""):
        # from bottom of loop body up via left rail to diamond
        self.d.line([(x_bot, y_bot), (x_rail, y_bot), (x_rail, y_top), (x_top, y_top)], fill="#2E7D32", width=3)
        self.d.polygon([(x_top, y_top), (x_top - 14, y_top - 8), (x_top - 14, y_top + 8)], fill="#2E7D32")
        if label:
            tw, th = ts(self.d, label, FN)
            self.d.text((x_rail + 8, (y_top + y_bot) / 2 - th / 2), label, fill="#2E7D32", font=FN)

    def dashed_box(self, x, y, w, h, text):
        # approximate dashed by outline + light fill
        self.d.rounded_rectangle([x, y, x + w, y + h], radius=12, fill="#FFEBEE", outline="#C62828", width=2)
        self._ctext(x, y, w, h, text, FN)

    def legend(self, items: List[Tuple[int, str]], y):
        x = EDGE
        for opt, name in items:
            fill, border = self._fill(opt)
            self.d.rounded_rectangle([x, y, x + 26, y + 26], radius=6, fill=fill, outline=border, width=2)
            self.d.text((x + 36, y + 2), name, fill="#333", font=FN)
            x += 36 + ts(self.d, name, FN)[0] + EDGE // 2
        return y + 40

    def save(self, names: List[str]):
        ART.mkdir(parents=True, exist_ok=True)
        for name in names:
            self.im.save(OUT / f"{name}.png")
            try:
                self.im.convert("RGB").save(OUT / f"{name}.pdf", "PDF", resolution=150.0)
            except Exception:
                pass
            self.im.save(ART / f"{name}.png")
            print("OK", name, self.W, "x", self.H)


# ---------------------------------------------------------------------------
# fig-950-opt-map: THREE COLUMNS = three optimization axes (not Encaps serial)
# ---------------------------------------------------------------------------
def render_opt_map():
    c = C(1600, 1100, "950 batch opts: three axes (not a serial Encaps diary)")
    # three columns
    cols = [
        (EDGE, 100, 440, 780, "O1 External schedule", "#FFFDE7", "#F9A825"),
        (EDGE + 480, 100, 520, 780, "O3–O9 RegTensor plane", "#E8F5E9", "#2E7D32"),
        (EDGE + 1040, 100, 440, 780, "O6 MIX Cube side-path", "#E3F2FD", "#1565C0"),
    ]
    for x, y, w, h, title, fill, border in cols:
        c.band(x, y, w, h, title, fill=fill, border=border)

    # Col1: parallel AIV lanes
    c.box("b", EDGE + 40, 160, 360, 70, "one Host API\nbatch B (e.g. 3584)", 1)
    ys = 280
    for i, lab in enumerate(["AIV0: r0,r56,…", "AIV1: r1,r57,…", "AIV… ≈56 lanes"]):
        c.box(f"a{i}", EDGE + 40, ys + i * 110, 360, 80, lab, 1)
    c.box("tax", EDGE + 40, 640, 360, 90, "amortize ACL launch\n+ sync over B ops", 1)
    c.arrow_down(EDGE + 220, 230, EDGE + 220, 280)
    # parallel mark
    c.d.text((EDGE + 50, 250), "parallel across AIVs", fill="#F9A825", font=FN)

    # Col2: residency — ops stay in RegTensor bank
    c.box("gm", EDGE + 520, 160, 440, 70, "GM request strip", 2)
    c.box("reg", EDGE + 520, 300, 440, 280,
          "RegTensor / __simd_vf__\n\nKeccak | NTT butterfly\nBasemul | MatrixDot\nCodec Compress\n\nintermediates stay in VRF", 2)
    c.dashed_box(EDGE + 520, 640, 440, 90, "avoid: per-step LocalTensor\nUB round-trips")
    c.arrow_down(EDGE + 740, 230, EDGE + 740, 300)
    c.d.line([(EDGE + 740, 580), (EDGE + 740, 640)], fill="#C62828", width=2)

    # Col3: AIV || AIC
    c.box("na", EDGE + 1080, 180, 360, 160, "AIV lane\nSoA Keccak PRF\nCBD / PackTile", 2)
    c.box("nc", EDGE + 1080, 400, 360, 160, "AIC lane (MIX 1:2)\nLoadData + Mmad\nFixpipe → UB", 3)
    c.box("nx", EDGE + 1080, 620, 360, 100, "CrossCore pipeline\nPack || CubeTile", 3)
    c.d.text((EDGE + 1090, 355), "concurrent", fill="#1565C0", font=FN)
    # double arrow between na and nc
    c.d.line([(EDGE + 1260, 340), (EDGE + 1260, 400)], fill="#1565C0", width=3)
    c.d.line([(EDGE + 1240, 400), (EDGE + 1260, 340), (EDGE + 1280, 400)], fill="#1565C0", width=3)

    c.legend(
        [
            (1, "O1 multi-AIV batch"),
            (2, "RegTensor hot path"),
            (3, "Cube noise NTT only"),
        ],
        920,
    )
    c.d.text(
        (EDGE, 980),
        "Main-path NTT/basemul stay on AIV RegTensor; Cube does noise FwdNTT only — not a Tag5T e2e spine.",
        fill="#455A64",
        font=FN,
    )
    c.save(["fig-950-opt-map"])


# ---------------------------------------------------------------------------
# fig-950-arch: Host bar + parallel AIV swimlanes
# ---------------------------------------------------------------------------
def render_arch():
    c = C(1500, 980, "950 architecture: one launch → parallel request lanes")
    c.band(EDGE, 90, 1300, 120, "Host", fill="#FFF8E1", border="#F9A825")
    c.box("h", EDGE + 40, 120, 1220, 70,
          "Host API(B)  ·  pick launch set (matrix / noise / flow)  ·  ACL blocks≈min(B,56)  ·  Sync", 1)

    c.band(EDGE, 260, 1300, 520, "Device  (AIV_ONLY main; noise may MIX_AIC_1_2)", fill="#E8F5E9", border="#2E7D32")

    # parallel lanes
    lane_w, lane_h = 280, 280
    labels = [
        ("AIV0", "GetBlockIdx=0\nr = 0,56,112,…\nProcessOneRequest\nRegTensor bricks"),
        ("AIV1", "GetBlockIdx=1\nr = 1,57,113,…\nsame bricks"),
        ("AIV2", "GetBlockIdx=2\nr = 2,58,…"),
        ("AIV…", "… up to ≈56\nindependent strips"),
    ]
    x0 = EDGE + 40
    for i, (title, body) in enumerate(labels):
        x = x0 + i * (lane_w + 40)
        c.box(f"l{i}", x, 320, lane_w, lane_h, f"{title}\n\n{body}", 2)

    # optional cube lane on the right outside band? inside
    c.box("cube", EDGE + 40, 640, 1220, 80,
          "optional parallel: AIC Noise-Cube groups (≈AIV/2) for CBD→FwdNTT only", 3)

    c.box("out", EDGE + 300, 820, 800, 70, "GM writeback per strip:  c‖K  /  ek‖dk  /  ss", 1)
    c.d.text(
        (EDGE, 910),
        "≠ 910 full-chip: not one Ops12 per block — one launch, many AIVs share B independent requests.",
        fill="#455A64",
        font=FN,
    )
    c.save(["fig-950-arch"])


# ---------------------------------------------------------------------------
# fig-950-batch: diamond + right column loop (O2 grammar)
# ---------------------------------------------------------------------------
def render_batch():
    c = C(1400, 1000, "950 independent_batch tiling (loop structure)")
    cx, cy = 420, 280
    c.box("in", 250, 90, 340, 70, "tiling: B, blocks b, T", 1)
    c.diamond("d", cx, cy, 160, 90, "bid ≥ B ?", 1)
    c.box("ret", 120, 420, 200, 70, "return", 0)
    # right column loop body
    rx = 700
    c.box("t0", rx, 160, 520, 90, "tile ← bid·T\nstep b·T  until tile≥B", 1)
    c.box("t1", rx, 320, 520, 100, "for s ← 0 .. T-1\n  r ← tile+s  (if r≥B break)", 1)
    c.box("t2", rx, 500, 520, 120, "ProcessOneRequest(r)\nGM base += r·Stride\ncall RegTensor bricks", 2)

    c.arrow_down(cx, 160, cx, cy - 90)
    # diamond to return (yes)
    c.d.line([(cx - 160, cy), (220, cy), (220, 420)], fill="#37474F", width=3)
    c.d.polygon([(220, 420), (212, 406), (228, 406)], fill="#37474F")
    c.d.text((80, cy - 20), "yes", fill="#546E7A", font=FN)
    # diamond to right (no)
    c.arrow_right(cx + 160, cy, rx, 210, "no")
    c.arrow_down(rx + 260, 250, rx + 260, 320)
    c.arrow_down(rx + 260, 420, rx + 260, 500)
    # back edge
    c.back_left(rx, 210, rx, 620, rx - 40, "next tile")

    c.box("note", 120, 720, 1100, 140,
          "Structure: many AIVs each own a residue class of r.\n"
          "Value of the opt = launch/sync tax amortized over B (default 3584),\n"
          "not a serial walk through FIPS steps.", 1)
    c.save(["fig-950-batch"])


# ---------------------------------------------------------------------------
# fig-950-reg: residency diagram — ops share RegTensor bank
# ---------------------------------------------------------------------------
def render_reg():
    c = C(1500, 900, "950 RegTensor residency (hot path stays in VRF)")
    c.box("gm_in", EDGE, 120, 260, 100, "GM strip\nin", 1)
    c.box("gm_out", 1140, 120, 260, 100, "GM strip\nout", 1)

    # central VRF bank
    c.band(400, 100, 680, 520, "vector register file  (RegTensor)", fill="#E8F5E9", border="#2E7D32")
    ops = [
        (430, 160, "Keccak VF\nθ ρπ χ ι"),
        (650, 160, "NTT VF\n7-stage BF"),
        (870, 160, "Basemul VF\nMont + ζ"),
        (430, 340, "MatrixDot VF\nfused Σcol"),
        (650, 340, "Codec VF\nCompress"),
        (870, 340, "Reject/CBD\nbit ops"),
    ]
    for i, (x, y, t) in enumerate(ops):
        c.box(f"o{i}", x, y, 180, 120, t, 2)

    c.arrow_right(EDGE + 260, 170, 400, 170, "LoadAlign")
    c.arrow_right(1080, 170, 1140, 170, "StoreAlign")

    c.dashed_box(400, 660, 680, 100,
                 "NOT the design: each brick → LocalTensor/UB → next brick\n"
                 "(that is 910-style residency, different cost class)")
    c.d.text(
        (EDGE, 800),
        "Gate: #if __NPU_ARCH__ == 3510 · files: keccak_* · mlkem_ntt_vf · basemul_vf · codec_vf",
        fill="#455A64",
        font=FN,
    )
    c.save(["fig-950-reg"])


# ---------------------------------------------------------------------------
# fig-950-ntt: diamond stage loop + right butterfly column
# ---------------------------------------------------------------------------
def render_ntt():
    c = C(1400, 1050, "950 NTT: register butterfly loop (not Tag5T spine)")
    cx = 380
    c.box("in", 220, 90, 320, 70, "poly[256] in UB", 2)
    c.diamond("d", cx, 280, 170, 100, "stage < 7 ?", 2)

    rx = 720
    c.box("b0", rx, 140, 520, 90, "chunk ∈ {0,64}\nArange → (i,j)  Gather a,b", 2)
    c.box("b1", rx, 280, 520, 100, "LoadAlign ω\nCT: t=mont(b·ω); b=a-t; a=a+t\nGS: +entry×1441 mont", 2)
    c.box("b2", rx, 430, 520, 100, "if stage==6:\nfused Barrett+canonical\n(no outer reduce pass)", 2)

    c.box("out", 220, 560, 320, 80, "poly[256]\ncanonical out", 2)
    c.box("tag", 220, 720, 1000, 120,
          "Contrast Tag5T (910 Cube path):\n"
          "AIV encode → AIC MMAD → AIV merge\n"
          "Here: all butterflies on AIV RegTensor · MlKemNttVF / RegisterNttVF", 0)

    c.arrow_down(cx, 160, cx, 180)
    c.arrow_right(cx + 170, 280, rx, 185, "yes")
    c.arrow_down(rx + 260, 230, rx + 260, 280)
    c.arrow_down(rx + 260, 380, rx + 260, 430)
    c.back_left(rx, 185, rx, 530, rx - 50, "stage++")
    # no → out
    c.d.line([(cx, 380), (cx, 560)], fill="#37474F", width=3)
    c.d.polygon([(cx, 560), (cx - 8, 546), (cx + 8, 546)], fill="#37474F")
    c.d.text((cx + 16, 450), "no", fill="#546E7A", font=FN)
    c.save(["fig-950-ntt"])


# ---------------------------------------------------------------------------
# fig-950-noise: time-overlap swimlanes AIV || AIC
# ---------------------------------------------------------------------------
def render_noise():
    c = C(1500, 950, "950 noise: AIV || AIC overlapped pipeline")
    # time axis
    c.d.text((EDGE, 80), "time →", fill="#546E7A", font=FM)
    c.d.line([(EDGE + 80, 95), (1400, 95)], fill="#90A4AE", width=2)

    # AIV lane
    c.band(EDGE, 140, 1300, 280, "AIV lane", fill="#E8F5E9", border="#2E7D32")
    c.box("a1", EDGE + 40, 190, 360, 160, "SoA Keccak PRF\n64 streams\nRegTensor", 2)
    c.box("a2", EDGE + 460, 190, 360, 160, "CBD + PackTile\nbit extract\n→ half pack", 2)
    c.box("a3", EDGE + 880, 190, 360, 160, "ConsumeTile\nwrite rhat /\nskip later AIV NTT", 2)
    c.arrow_right(EDGE + 400, 270, EDGE + 460, 270)
    c.arrow_right(EDGE + 820, 270, EDGE + 880, 270)

    # AIC lane
    c.band(EDGE, 480, 1300, 280, "AIC lane  (MIX 1:2)", fill="#E3F2FD", border="#1565C0")
    c.box("c1", EDGE + 250, 530, 400, 160, "wait Pack\nLoadData half panels", 3)
    c.box("c2", EDGE + 720, 530, 400, 160, "CubeTile\nMmad(m×64×128)\nFixpipe → UB", 3)
    c.arrow_right(EDGE + 650, 610, EDGE + 720, 610)

    # crosscore braces between lanes
    c.d.line([(EDGE + 640, 350), (EDGE + 640, 530)], fill="#6A1B9A", width=3)
    c.d.text((EDGE + 650, 420), "CrossCore\nPack || Mmad", fill="#6A1B9A", font=FN)

    c.d.text(
        (EDGE, 800),
        "Overlap is the opt: CBD pack on AIV runs ahead while AIC Mmads prior tile.\n"
        "Main-path poly NTT remains AIV RegTensor — Cube only noise FwdNTT.",
        fill="#455A64",
        font=FN,
    )
    c.save(["fig-950-noise"])


# ---------------------------------------------------------------------------
# fig-950-launch: hardware mapping columns (not KeyGen step list)
# ---------------------------------------------------------------------------
def render_launch():
    c = C(1500, 980, "950 launch split: map compute segments → units")
    # header row: units
    c.box("u0", EDGE, 100, 400, 70, "many AIV\nRegTensor VF", 2)
    c.box("u1", EDGE + 460, 100, 400, 70, "AIC / MIX\nMmad Cube", 3)
    c.box("u2", EDGE + 920, 100, 400, 70, "AIV light\nFO / select", 4)

    # rows = segments
    rows = [
        ("SampleNTT Â\nmatrix_batch", True, False, False),
        ("CBD noise\nencnoise / noise", True, True, False),
        ("noise FwdNTT\nrhat cache", False, True, False),
        ("NTT / basemul / codec\nencaps_main / flow", True, False, False),
        ("Decaps FO select\ndecaps_select", False, False, True),
    ]
    y = 240
    for i, (name, aiv, cube, fo) in enumerate(rows):
        c.box(f"n{i}", EDGE - 20, y, 200, 90, name, 0)
        for j, flag in enumerate((aiv, cube, fo)):
            x = EDGE + 40 + j * 460
            if flag:
                opts = [2, 3, 4][j]
                c.box(f"c{i}{j}", x + 180, y, 200, 90, "runs here", opts)
            else:
                c.d.rounded_rectangle(
                    [x + 180, y, x + 380, y + 90], radius=12, fill="#FAFAFA", outline="#B0BEC5", width=2
                )
                c._ctext(x + 180, y, 200, 90, "—", FN)
        y += 120

    c.d.text(
        (EDGE, 880),
        "Why split launches: match each FIPS segment to the unit that owns its cost model\n"
        "(VF density vs Mmad vs branchless FO) — not an engineering ritual.",
        fill="#455A64",
        font=FN,
    )
    c.save(["fig-950-launch"])


if __name__ == "__main__":
    render_opt_map()
    render_arch()
    render_batch()
    render_reg()
    render_ntt()
    render_noise()
    render_launch()
