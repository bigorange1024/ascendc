#!/usr/bin/env python3
"""Render 910B3 opt-solution flowcharts in the O2 v5.4 style."""
from __future__ import annotations

from dataclasses import dataclass
from pathlib import Path
from typing import Iterable, List, Optional, Sequence, Tuple, Union

from PIL import Image, ImageDraw, ImageFont

OUT = Path(__file__).resolve().parent
ART = Path("/opt/cursor/artifacts")
OPT = {
    1: ("#FFF8E1", "#F9A825"),
    2: ("#E8F5E9", "#2E7D32"),
    3: ("#E3F2FD", "#1565C0"),
}


def font(sz: int) -> ImageFont.ImageFont:
    try:
        return ImageFont.truetype("/usr/share/fonts/truetype/wqy/wqy-microhei.ttc", sz)
    except Exception:
        return ImageFont.load_default()


FT, FB, FS, FN, FMARK = font(30), font(20), font(17), font(15), font(18)


def ts(draw: ImageDraw.ImageDraw, t: str, f) -> Tuple[int, int]:
    b = draw.textbbox((0, 0), t, font=f)
    return b[2] - b[0], b[3] - b[1]


@dataclass
class Node:
    kind: str  # oval/box/dia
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


class Canvas:
    def __init__(self, w: int, h: int, title: str):
        self.W, self.H = w, h
        self.im = Image.new("RGB", (w, h), "#FFFFFF")
        self.d = ImageDraw.Draw(self.im)
        self.d.rectangle([0, 0, w, 56], fill="#1565C0")
        self.d.text((18, 14), title, fill="#FFF", font=FB)
        self.nodes: dict[str, Node] = {}

    def ctext(self, cx, cy, text, f, fill="#000"):
        lines = text.split("\n")
        sizes = [ts(self.d, line, f) for line in lines]
        th = sum(h for _, h in sizes) + max(0, len(lines) - 1) * 2
        y = cy - th / 2.0
        for line, (w, h) in zip(lines, sizes):
            self.d.text((cx - w / 2, y), line, fill=fill, font=f)
            y += h + 2

    def draw_node(self, n: Node):
        if n.kind == "oval":
            self.d.ellipse([n.left(), n.top(), n.right(), n.bot()], fill="#F5F5F5", outline="#000", width=3)
            self.ctext(n.cx, n.cy, n.text, FB)
        elif n.kind == "dia":
            pts = [(n.cx, n.top()), (n.right(), n.cy), (n.cx, n.bot()), (n.left(), n.cy)]
            self.d.polygon(pts, fill="#FFF", outline="#000")
            self.d.line(pts + [pts[0]], fill="#000", width=3)
            self.ctext(n.cx, n.cy, n.text, FS)
        else:
            if n.opt:
                fill, stroke = OPT[n.opt]
                width = 4
            else:
                fill, stroke, width = "#FFFFFF", "#000000", 2
            self.d.rectangle([n.left(), n.top(), n.right(), n.bot()], fill=fill, outline=stroke, width=width)
            self.ctext(n.cx, n.cy, n.text, FS)
            if n.opt:
                bx, by = n.left() - 28, n.top() - 4
                self.d.ellipse([bx, by, bx + 24, by + 24], fill=OPT[n.opt][1], outline=OPT[n.opt][1])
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

    def arrow_down(self, a: Node, b: Node, lab: Optional[str] = None):
        x = a.cx
        self.d.line([(x, a.bot()), (x, b.top())], fill="#111", width=3)
        self.tip(x, b.top(), 0, 1)
        if lab:
            self.d.text((x + 8, (a.bot() + b.top()) / 2 - 8), lab, fill="#333", font=FN)

    def arrow_right(self, a: Node, b: Node, lab: Optional[str] = None):
        y = a.cy
        self.d.line([(a.right(), y), (b.left(), y)], fill="#111", width=3)
        self.tip(b.left(), y, 1, 0)
        if lab:
            w, _ = ts(self.d, lab, FN)
            self.d.text(((a.right() + b.left()) / 2 - w / 2, y - 20), lab, fill="#333", font=FN)

    def polyline(self, points: Sequence[Tuple[float, float]], tip_dir: Tuple[float, float]):
        for p, q in zip(points, points[1:]):
            self.d.line([p, q], fill="#111", width=3)
        self.tip(points[-1][0], points[-1][1], tip_dir[0], tip_dir[1])

    def chain_down(self, names: Sequence[str]):
        for a, b in zip(names, names[1:]):
            self.arrow_down(self.nodes[a], self.nodes[b])

    def add(self, key: str, node: Node):
        self.nodes[key] = node
        self.draw_node(node)

    def legend(self, rows: Sequence[Tuple[int, str, str]], y0: float):
        self.d.rectangle([40, y0, self.W - 40, y0 + 48 + 40 * len(rows)], outline="#90A4AE", width=2)
        self.d.text((56, y0 + 12), "优化落点编号 = 读图时该手段首次出现的先后；同类手段共用同一号", fill="#000", font=FB)
        y = y0 + 48
        for opt, title, detail in rows:
            fill, stroke = OPT[opt]
            self.d.rectangle([56, y, 96, y + 26], fill=fill, outline=stroke, width=3)
            self.d.ellipse([104, y + 1, 130, y + 27], fill=stroke)
            mw, _ = ts(self.d, str(opt), FMARK)
            self.d.text((117 - mw / 2, y + 3), str(opt), fill="#FFF", font=FMARK)
            self.d.text((142, y + 3), f"{title}  —  {detail}", fill="#212121", font=FN)
            y += 40
        return y + 8

    def save(self, names: Iterable[str], crop_bottom: float):
        im2 = self.im.crop((0, 0, self.W, min(self.H, int(crop_bottom))))
        ART.mkdir(parents=True, exist_ok=True)
        for name in names:
            png = OUT / f"{name}.png"
            pdf = OUT / f"{name}.pdf"
            im2.save(png)
            im2.convert("RGB").save(pdf, "PDF", resolution=160)
            im2.save(ART / f"{name}.png")
            print("wrote", png)


def vertical_flow(
    title: str,
    steps: Sequence[Tuple[str, str, int]],
    legend: Sequence[Tuple[int, str, str]],
    out_names: Sequence[str],
    *,
    width: int = 1200,
    box_rw: int = 220,
) -> None:
    """Simple top-to-bottom flow: start + steps + end."""
    n = len(steps)
    h = 120 + n * 78 + 280
    c = Canvas(width, h, title)
    cx = width // 2
    y = 120
    c.add("start", Node("oval", cx, y, 48, 22, "开始"))
    prev = "start"
    y += 75
    for i, (key, text, opt) in enumerate(steps):
        # auto width by text
        tw, _ = ts(c.d, max(text.split("\n"), key=len), FS)
        rw = max(box_rw, tw // 2 + 28)
        rh = 22 if "\n" not in text else 30
        c.add(key, Node("box", cx, y, rw, rh, text, opt=opt))
        c.arrow_down(c.nodes[prev], c.nodes[key])
        prev = key
        y += 78 if rh == 22 else 90
    c.add("end", Node("oval", cx, y, 48, 22, "结束"))
    c.arrow_down(c.nodes[prev], c.nodes["end"])
    y = c.legend(legend, c.nodes["end"].bot() + 40)
    c.save(out_names, y + 20)


def render_all() -> None:
    # ---- O1: one-launch Encrypt chain ----
    vertical_flow(
        "O1 解决方案：Encrypt 单 launch 全链（突出优化点）",
        [
            ("launch", "1× aclrtLaunchKernel\nAIV-only · blockDim=1", 1),
            ("decode", "ByteDecode₁₂(ek) → (t̂, ρ)", 0),
            ("sample", "SampleNTT(ρ,j,i) 填 Â", 2),
            ("cbd", "CBD(r) → (r′,e₁,e₂)", 2),
            ("fwd", "ŷ ← FwdNtt(r′)", 2),
            ("bmul", "BasemulAdd 行累加 → û / v̂", 2),
            ("inv", "u,v ← InvNtt(·)+噪声/消息", 2),
            ("comp", "c₁‖c₂ ← Compress/Encode", 3),
            ("ret", "写回 GM；Host 一次 sync", 3),
        ],
        [
            (1, "一次 AIV launch", "先见 1× aclrtLaunchKernel；全链同核"),
            (2, "设备侧连续计算", "SampleNTT→NTT→Basemul→INTT 不回 Host"),
            (3, "同核收尾写出", "Compress/Encode 后一次写 GM + sync"),
        ],
        ["fig-910-o1-launch"],
        width=1280,
        box_rw=200,
    )

    # ---- O3: UB-resident basemul path ----
    vertical_flow(
        "O3 解决方案：NTT 域内积 + 衔接 INTT（突出优化点）",
        [
            ("keep", "FwdNtt 产物 ŷ 留在 UB", 1),
            ("acc0", "acc ← 0（UB 行累加器）", 1),
            ("loop", "对 j：BasemulAdd(acc, Â[p,j], ŷ[j])", 2),
            ("pair", "偶/奇 Gather → 向量乘加/约简", 2),
            ("pack", "打包 Gather 累加回 acc", 2),
            ("bar", "û[p] ← BarrettCanonical(acc)", 0),
            ("inv", "u ← InvNtt(û)+e₁（仍在 UB/同核）", 3),
            ("vpath", "⟨t̂,ŷ⟩ 路径同构得 v", 3),
        ],
        [
            (1, "ŷ/acc UB 驻留", "正变换后不写 GM；累加器同留 UB"),
            (2, "paired BasemulAdd", "偶奇 Gather + 向量乘加/约简/打包"),
            (3, "同核直接 InvNtt", "内积后立刻逆变换，GM 不参与权威传递"),
        ],
        ["fig-910-o3-ub"],
        width=1320,
        box_rw=230,
    )

    # ---- O4: SampleNTT on device ----
    vertical_flow(
        "O4 解决方案：设备侧 SampleNTT（突出优化点）",
        [
            ("seed", "Host 只下发短种子 ρ（及下标）", 1),
            ("init", "SHAKE128.Init / Absorb(ρ‖j‖i)", 2),
            ("sq", "Squeeze 固定 672B（不足再补）", 2),
            ("rej", "每 3 字节拆 d₁,d₂；d<q 则写入 a[n]", 3),
            ("done", "得到 a∈Z_q^N；CBD 同核衔接", 3),
        ],
        [
            (1, "Host 薄输入", "不下发整幅 Â；只传 ρ 等短字节"),
            (2, "核内 XOF", "SHAKE128 吸收/挤出在设备侧完成"),
            (3, "拒绝采样就地填 poly", "rej 写入 a[]，与后续 NTT 同核衔接"),
        ],
        ["fig-910-o4-samplentt"],
        width=1280,
        box_rw=240,
    )

    # ---- O5: compress in-kernel ----
    vertical_flow(
        "O5 解决方案：同核 Compress/ByteEncode（突出优化点）",
        [
            ("ready", "INTT+加噪得时域 u,v（同核）", 1),
            ("cu", "c₁ ← Compress_{d_u}(u)", 2),
            ("cv", "c₂ ← Compress_{d_v}(v)", 2),
            ("enc", "ByteEncode / 拼 c=c₁‖c₂", 2),
            ("out", "一次写 GM（Encaps 同核写 K）", 3),
        ],
        [
            (1, "承接同核前段", "不另开 launch；直接吃 INTT 结果"),
            (2, "压缩编码就地做", "Compress + ByteEncode 在同一 AIV"),
            (3, "一次写出", "密文/共享密钥写 GM，无尾段二次启动"),
        ],
        ["fig-910-o5-compress"],
        width=1280,
        box_rw=220,
    )

    # ---- E2E overview as solution ops chain ----
    vertical_flow(
        "单核 AIV 全链解决方案：一次 launch 串起 O4→O2→O3→O5",
        [
            ("l", "1× AIV launch", 1),
            ("o4", "O4 SampleNTT / CBD", 0),
            ("o2", "O2 FwdNtt(ŷ)", 0),
            ("o3", "O3 BasemulAdd + InvNtt", 0),
            ("o5", "O5 Compress / Encode → c", 0),
            ("sync", "Host 一次 Synchronize", 1),
        ],
        [
            (1, "单次启停", "一次 launch + 一次 sync 包住全链"),
        ],
        ["fig-910-aiv-e2e"],
        width=1200,
        box_rw=200,
    )

    # ---- fullchip ----
    vertical_flow(
        "满核解决方案：一次 launch · blockDim=N（突出优化点）",
        [
            ("prep", "Host 备 N 份 I/O 条带", 0),
            ("launch", "1× aclrtLaunchKernel(blockDim=N)", 1),
            ("bid", "bid ← GetBlockIdx()", 2),
            ("chk", "若 bid≥N 则 return", 0),
            ("run", "RunOneInstance(In[bid],Out[bid],LUT)", 2),
            ("stat", "测 T_N；η=T₁/T_N；op/s=N/T_N", 3),
        ],
        [
            (1, "一次卡级 launch", "启动次数与实例数解耦"),
            (2, "每 block 一份完整实例", "blockIdx=实例号；内部仍是 O1–O5"),
            (3, "卡级吞吐口径", "报告 T_N、η、op/s"),
        ],
        ["fig-910-fullchip-flow"],
        width=1320,
        box_rw=250,
    )

    # ---- Cube Tag5T ----
    vertical_flow(
        "Cube 对照解决方案：Tag5T NTT（突出优化点）",
        [
            ("s1", "双 AIV Stage1：整 poly limb 编码", 1),
            ("sy1", "SoftSync 等 AIV 完成", 2),
            ("s2", "AIC Stage2：两次 MMAD(E,M₀/M₁)", 3),
            ("sy2", "SoftSync 等 AIC", 2),
            ("s3", "AIV Stage3：merge + mod → F̂", 1),
        ],
        [
            (1, "AIV 编解码/归约", "Stage1 limb 编码；Stage3 merge+mod"),
            (2, "SoftSync 握手", "AIV↔AIC 阶段屏障"),
            (3, "AIC 矩阵乘扛 Stage2", "固定形状 int8 MMAD"),
        ],
        ["fig-910-cube-flow"],
        width=1280,
        box_rw=230,
    )


if __name__ == "__main__":
    render_all()
