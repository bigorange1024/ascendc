#!/usr/bin/env python3
"""Ascend950 batch-opt flowcharts: compute stages + optimization marks."""
from __future__ import annotations

from pathlib import Path
from typing import List, Tuple

from PIL import Image, ImageDraw, ImageFont

OUT = Path(__file__).resolve().parent
ART = Path("/opt/cursor/artifacts")

OPT = {
    1: ("#FFF8E1", "#F9A825"),  # batch / launch
    2: ("#E8F5E9", "#2E7D32"),  # RegTensor VF
    3: ("#E3F2FD", "#1565C0"),  # Cube / MIX
    4: ("#F3E5F5", "#7B1FA2"),  # codec / FO
}


def font(sz: int):
    for p in (
        "/usr/share/fonts/truetype/wqy/wqy-microhei.ttc",
        "/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc",
    ):
        try:
            return ImageFont.truetype(p, sz)
        except Exception:
            pass
    return ImageFont.load_default()


FB, FS, FN, FT = font(26), font(20), font(16), font(22)


def ts(d, t, f):
    b = d.textbbox((0, 0), t, font=f)
    return b[2] - b[0], b[3] - b[1]


class C:
    def __init__(self, w, h, title):
        self.W, self.H = w, h
        self.im = Image.new("RGB", (w, h), "#FFFFFF")
        self.d = ImageDraw.Draw(self.im)
        self.d.rectangle([0, 0, w, 58], fill="#0D47A1")
        self.d.text((18, 14), title, fill="#FFF", font=FB)
        self.nodes = {}

    def box(self, key, x, y, w, h, text, opt=0, oval=False):
        fill, border = OPT.get(opt, ("#ECEFF1", "#546E7A"))
        if oval:
            self.d.ellipse([x, y, x + w, y + h], fill=fill, outline=border, width=3)
        else:
            self.d.rounded_rectangle([x, y, x + w, y + h], radius=12, fill=fill, outline=border, width=3)
        # opt badge
        if opt:
            self.d.ellipse([x + 6, y + 6, x + 34, y + 34], fill=border)
            tw, th = ts(self.d, str(opt), FN)
            self.d.text((x + 20 - tw / 2, y + 20 - th / 2), str(opt), fill="#FFF", font=FN)
        lines = text.split("\n")
        sizes = [ts(self.d, ln, FS) for ln in lines]
        th = sum(h for _, h in sizes) + 4 * (len(lines) - 1)
        yy = y + (h - th) / 2
        for ln, (lw, lh) in zip(lines, sizes):
            self.d.text((x + (w - lw) / 2, yy), ln, fill="#111", font=FS)
            yy += lh + 4
        self.nodes[key] = (x, y, w, h)

    def arrow(self, a, b, label=""):
        ax, ay, aw, ah = self.nodes[a]
        bx, by, bw, bh = self.nodes[b]
        x0, y0 = ax + aw / 2, ay + ah
        x1, y1 = bx + bw / 2, by
        self.d.line([(x0, y0), (x1, y1)], fill="#37474F", width=3)
        # arrow head
        self.d.polygon([(x1, y1), (x1 - 7, y1 - 12), (x1 + 7, y1 - 12)], fill="#37474F")
        if label:
            lw, lh = ts(self.d, label, FN)
            self.d.text(((x0 + x1) / 2 - lw / 2 + 14, (y0 + y1) / 2 - lh / 2), label, fill="#455A64", font=FN)

    def harrow(self, a, b, label=""):
        ax, ay, aw, ah = self.nodes[a]
        bx, by, bw, bh = self.nodes[b]
        x0, y0 = ax + aw, ay + ah / 2
        x1, y1 = bx, by + bh / 2
        self.d.line([(x0, y0), (x1, y1)], fill="#37474F", width=3)
        self.d.polygon([(x1, y1), (x1 - 12, y1 - 7), (x1 - 12, y1 + 7)], fill="#37474F")
        if label:
            lw, lh = ts(self.d, label, FN)
            self.d.text(((x0 + x1) / 2 - lw / 2, y0 - lh - 4), label, fill="#455A64", font=FN)

    def note(self, x, y, text, fill="#FFFDE7"):
        lines = text.split("\n")
        sizes = [ts(self.d, ln, FN) for ln in lines]
        w = max(s[0] for s in sizes) + 24
        h = sum(s[1] for s in sizes) + 8 * len(lines) + 8
        self.d.rounded_rectangle([x, y, x + w, y + h], radius=8, fill=fill, outline="#F9A825", width=2)
        yy = y + 10
        for ln, (lw, lh) in zip(lines, sizes):
            self.d.text((x + 12, yy), ln, fill="#5D4037", font=FN)
            yy += lh + 6

    def legend(self, items: List[Tuple[int, str, str]], y):
        x = 24
        for opt, name, desc in items:
            fill, border = OPT[opt]
            self.d.rounded_rectangle([x, y, x + 28, y + 28], radius=6, fill=fill, outline=border, width=2)
            self.d.text((x + 8, y + 4), str(opt), fill=border, font=FN)
            self.d.text((x + 36, y + 2), f"{name} — {desc}", fill="#333", font=FN)
            x += 28 + ts(self.d, f"{name} — {desc}", FN)[0] + 48
        return y + 40

    def save(self, names: List[str], bottom_y=None):
        # trim unused bottom if needed
        for name in names:
            path = OUT / f"{name}.png"
            self.im.save(path)
            # also PDF via PIL if possible — save PNG and convert with img2pdf or just PNG
            try:
                rgb = self.im.convert("RGB")
                rgb.save(OUT / f"{name}.pdf", "PDF", resolution=150.0)
            except Exception:
                pass
            ART.mkdir(parents=True, exist_ok=True)
            self.im.save(ART / f"{name}.png")
            print("OK", name, self.W, self.H)


def render_opt_map():
    """Encaps compute pipeline annotated with O1–O9."""
    c = C(1400, 1650, "950 Encaps：计算过程 × 优化点（第三方批处理）")
    cx, bw, bh = 520, 420, 88
    stages = [
        ("s0", "Host API 一次吞 B 条请求\nindependent_batch", 1),
        ("s1", "G / H / PRF（SHAKE）\nKeccak RegTensor 管道", 2),
        ("s2", "SampleNTT(Â)\nmatrix_batch 分组拒绝采样", 2),
        ("s3", "CBD(y,e1,e2)\n[+ 可选 Cube 正向 NTT]", 3),
        ("s4", "NTT(y) 寄存器 7 级蝶形\nMlKemNttVF / RegisterNtt", 2),
        ("s5", "û ← Â ∘ ŷ 基乘累加\nBasemul / MatrixDot VF", 2),
        ("s6", "INTT + Compress/Encode\nCodec RegTensor", 4),
        ("s7", "写出 c‖K 到各请求 GM 条带", 1),
    ]
    y = 90
    for i, (k, t, o) in enumerate(stages):
        c.box(k, cx, y, bw, bh, t, opt=o)
        if i:
            c.arrow(stages[i - 1][0], k)
        y += bh + 55

    # side notes
    c.note(
        40,
        120,
        "外部调度 O1\n"
        "bid=GetBlockIdx()\n"
        "按 tile 覆盖 [0,B)\n"
        "B 默认 3584",
    )
    c.note(
        980,
        280,
        "内部执行面 O3–O5/O7–O9\n"
        "__simd_vf__ + RegTensor\n"
        "中间量停在向量寄存器\n"
        "门闸 __NPU_ARCH__==3510",
    )
    c.note(
        980,
        620,
        "Cube 支路 O6\n"
        "仅噪声正向 NTT\n"
        "AIV: PRF→CBD\n"
        "AIC: Mmad+Fixpipe\n"
        "主路径 NTT 仍是 AIV",
    )
    c.note(
        40,
        980,
        "代码锚点\n"
        "mlkem_encaps_main.cpp\n"
        "mlkem_*_vf.hpp\n"
        "keccak_* / noise_cube\n"
        "mlkem_flow_runtime.cpp",
    )
    c.legend(
        [
            (1, "批调度", "摊启动税"),
            (2, "RegTensor VF", "热循环算力"),
            (3, "MIX Cube", "噪声 NTT"),
            (4, "编解码/FO", "Compress 等"),
        ],
        y + 10,
    )
    c.save(["fig-950-opt-map"])


def render_arch():
    c = C(1300, 980, "950 批处理总体架构：Host 编排 + 设备积木")
    # host row
    c.box("h0", 80, 100, 220, 90, "Host API\n(B 条请求)", 1)
    c.box("h1", 360, 100, 260, 90, "runtime 选 launch 序列\nmatrix / noise / flow", 1)
    c.box("h2", 680, 100, 220, 90, "ACL launch\nblocks≈min(B,56)", 1)
    c.box("h3", 960, 100, 240, 90, "Synchronize\n计时窗含 H2D/D2H", 1)
    c.harrow("h0", "h1")
    c.harrow("h1", "h2")
    c.harrow("h2", "h3")

    # device
    c.box("d0", 200, 320, 900, 70, "设备侧：KERNEL_TYPE_AIV_ONLY 主核（噪声可用 MIX_AIC_1_2）", 0)
    c.box("a0", 120, 460, 240, 110, "AIV0\n请求 r0,r56,…\nProcessOneRequest", 2)
    c.box("a1", 420, 460, 240, 110, "AIV1\n请求 r1,r57,…", 2)
    c.box("a2", 720, 460, 240, 110, "AIV…\n最多 ≈56", 2)
    c.box("a3", 1020, 460, 180, 110, "可选 AIC\n噪声 Cube", 3)
    c.arrow("h2", "d0")
    c.arrow("d0", "a1")

    c.box("out", 400, 680, 500, 90, "各请求输出条带写回 GM\nc‖K / ek‖dk / ss", 1)
    c.arrow("a0", "out")
    c.arrow("a1", "out")
    c.arrow("a2", "out")

    c.note(80, 820, "与 910 满核不同：不是每 block 一份完整 Ops12，\n而是一次 launch 内多 AIV 分摊 B 个独立请求。")
    c.save(["fig-950-arch"])


def render_batch():
    c = C(1200, 900, "950 independent_batch：请求分核与 tiling")
    c.box("t", 400, 90, 400, 80, "tiling: batch B, blocks b\ntileRequests T", 1)
    c.box("b", 400, 220, 400, 80, "bid ← GetBlockIdx()\nif bid ≥ B: return", 1)
    c.box("l", 350, 370, 500, 100, "for tile ← bid·T … B\n  step b·T\n  for s ← 0..T-1: r=tile+s", 1)
    c.box("p", 350, 540, 500, 110, "ProcessOneRequest(r)\n条带基址 += r·Stride\n调用 RegTensor 积木", 2)
    c.arrow("t", "b")
    c.arrow("b", "l")
    c.arrow("l", "p")
    # back edge note
    c.note(80, 700, "同一 AIV 用步长 b·T 吃完自己的请求子集；\nB=3584 时启动/同步税被摊到数千次密钥操作上。")
    c.save(["fig-950-batch"])


def render_reg():
    c = C(1500, 720, "950 RegTensor 热路径：单请求内计算如何被加速")
    stages = [
        ("g", "GM 条带\nek / m / …", 1),
        ("k", "Keccak VF\nG/H/PRF", 2),
        ("n", "NTT VF\n7 级蝶形", 2),
        ("m", "Basemul VF\nMont + ζ", 2),
        ("c", "Codec VF\nCompress", 4),
        ("o", "写回 GM\nc‖K", 1),
    ]
    x = 40
    for i, (k, t, o) in enumerate(stages):
        c.box(k, x, 160, 200, 120, t, opt=o)
        if i:
            c.harrow(stages[i - 1][0], k)
        x += 240
    c.box("ub", 500, 380, 480, 90, "避免：每步落回 LocalTensor/UB 再搬出\n中间量停在 RegTensor 通道", 0)
    c.note(
        40,
        520,
        "代码：keccak_vector_pipeline / keccak_single · mlkem_ntt_vf · mlkem_basemul_vf · mlkem_codec_vf\n"
        "入口：DeviceOperators::transform / muladd / permute（mlkem_encaps_main.cpp）\n"
        "门闸：#if __NPU_ARCH__ == 3510",
    )
    c.save(["fig-950-reg"])


def render_ntt():
    c = C(1300, 1100, "950 NTT 优化：寄存器蝶形（非 Tag5T）")
    c.box("in", 450, 90, 360, 80, "poly[256] in UB\n__ubuf__ int32", 2)
    c.box("s", 400, 230, 460, 120, "for stage=0..6\n  chunk 0/64：Arange→index/other\n  Gather a,b；LoadAlign ω", 2)
    c.box("ct", 180, 430, 400, 120, "正向 CT\nt=mont(b·ω)\nb=a-t；a=a+t", 2)
    c.box("gs", 680, 430, 400, 120, "逆向 GS\n+入口×1441 mont\nBarrett on sum", 2)
    c.box("f", 400, 640, 460, 100, "stage==6：融合 Barrett\n+符号修正 → canonical\n省掉外层二次约化", 2)
    c.box("out", 450, 820, 360, 80, "写回 poly[256]\n供 basemul / Compress", 2)
    c.arrow("in", "s")
    c.arrow("s", "ct")
    c.arrow("s", "gs")
    c.arrow("ct", "f")
    c.arrow("gs", "f")
    c.arrow("f", "out")
    c.note(
        40,
        960,
        "对照 910 Tag5T：AIV 编码 → AIC MMAD → AIV merge。\n"
        "950 主路径：MlKemNttVF / MlKemRegisterNttVF，全程 AIV 寄存器。",
    )
    c.save(["fig-950-ntt"])


def render_noise():
    c = C(1400, 980, "950 噪声路径优化：AIV CBD + 可选 Cube 正向 NTT")
    c.box("h", 500, 90, 400, 70, "Host launch encnoise / noise_cube", 1)
    c.box("a", 120, 250, 500, 160, "AIV\n64-stream SoA Keccak PRF\nNoiseCubeCbd / PackTile\nRegTensor 位操作→CBD 系数", 2)
    c.box("c", 760, 250, 500, 160, "AIC（MIX 1:2）\nLoadData half 打包\nMmad(m×64×128)\nFixpipe → UB", 3)
    c.box("x", 420, 500, 560, 100, "CrossCore 握手\nAIV Pack ∥ AIC CubeTile 流水", 3)
    c.box("o", 420, 680, 560, 90, "写出 rhat / 噪声 NTT 域缓存\n主核可 SkipRForward（省 AIV NTT）", 1)
    c.arrow("h", "a")
    c.arrow("h", "c")
    c.arrow("a", "x")
    c.arrow("c", "x")
    c.arrow("x", "o")
    c.note(80, 820, "代码：mlkem_encaps_noise_cube.cpp · CubeTile() 内 Mmad\n主算术 NTT 仍走 AIV RegTensor；Cube 只啃噪声正向变换。")
    c.save(["fig-950-noise"])


def render_launch():
    c = C(1400, 900, "950 组件化算子流：按计算段拆 launch")
    # KeyGen
    c.box("k0", 60, 120, 280, 70, "KeyGen", 0)
    c.box("k1", 60, 230, 280, 70, "matrix_batch\nSampleNTT Â", 2)
    c.box("k2", 60, 340, 280, 70, "noise(+cube)\nCBD±NTT", 3)
    c.box("k3", 60, 450, 280, 70, "keygen_flow\nÂ∘ŝ+ê 等", 2)
    c.arrow("k0", "k1")
    c.arrow("k1", "k2")
    c.arrow("k2", "k3")
    # Encaps
    c.box("e0", 420, 120, 320, 70, "Encaps", 0)
    c.box("e1", 420, 230, 320, 70, "prepare + hash\nG/H", 2)
    c.box("e2", 420, 340, 320, 70, "encnoise(+cube)\ny,e1,e2", 3)
    c.box("e3", 420, 450, 320, 70, "encaps_main / fast_flow\nNTT·basemul·codec", 2)
    c.arrow("e0", "e1")
    c.arrow("e1", "e2")
    c.arrow("e2", "e3")
    # Decaps
    c.box("d0", 840, 120, 360, 70, "Decaps", 0)
    c.box("d1", 840, 230, 360, 70, "decaps_decrypt\nK-PKE.Decrypt", 2)
    c.box("d2", 840, 340, 360, 70, "re-Encaps 流水\n复用 Encaps 积木", 2)
    c.box("d3", 840, 450, 360, 70, "decaps_select\nFO 恒定时间选择", 4)
    c.arrow("d0", "d1")
    c.arrow("d1", "d2")
    c.arrow("d2", "d3")

    c.note(
        80,
        580,
        "拆段原因（优化，不是工程仪式）：\n"
        "· SampleNTT / CBD 可独立摊到多 AIV，并让 Cube 只接噪声 NTT；\n"
        "· 主算术核专注 RegTensor 蝶形与基乘；\n"
        "· Decaps 把 FO 选择从解密热路径拆出，避免秘密分支污染主循环。\n"
        "Host：mlkem_flow_runtime.cpp · launchFlow / launchEncapsNoise / launchDecapsPipeline",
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
