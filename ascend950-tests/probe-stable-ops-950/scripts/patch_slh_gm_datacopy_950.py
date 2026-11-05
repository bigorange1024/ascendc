#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Ascend950PR：SLH-DSA AIV 裸 `__gm__` 标量店对 Host 不可见（pk/sk 全 0）。
把各用例 aiv_slh_*.cpp 的 GmWrite/GmRead 改为文件作用域 32B 窗 DataCopy RMW，
并把 KeyGen/WOTS/Fors 等直写改为走 Gm*。

幂等：已含标记「950PR：裸 `__gm__` 标量店」则只补标量循环替换。
仅改 ascend950-tests/probe-stable-ops-950/slh-dsa/。
"""
from __future__ import annotations

import re
import sys
from pathlib import Path

PROBE_SLH = Path(__file__).resolve().parents[1] / "slh-dsa"

HELPERS = r'''
/* ------------------------------------------------------------------------- */
/* 950PR GM I/O：裸 `__gm__` 标量店对 Host 不可见（同 cube TraceMark）。     */
/* 经 32B 对齐窗 UB↔GM DataCopy RMW；Fors 批路径与 KeyGen 落盘共用。         */
/* ------------------------------------------------------------------------- */
__aicore__ inline void GmWrite(__gm__ uint8_t *dst, const uint8_t *src, uint32_t n)
{
    if (n == 0U) {
        return;
    }
    constexpr uint32_t kWin = 32U;
    AscendC::TPipe pipe;
    AscendC::TBuf<AscendC::TPosition::VECCALC> buf;
    pipe.InitBuffer(buf, kWin);
    AscendC::LocalTensor<uint8_t> ub = buf.Get<uint8_t>();
    uint32_t done = 0U;
    while (done < n) {
        const uint64_t addr = reinterpret_cast<uint64_t>(dst + done);
        const uint32_t mis = static_cast<uint32_t>(addr & static_cast<uint64_t>(kWin - 1U));
        __gm__ uint8_t *win = (dst + done) - mis;
        AscendC::GlobalTensor<uint8_t> gt;
        gt.SetGlobalBuffer(win, kWin);
        AscendC::PipeBarrier<PIPE_ALL>();
        AscendC::DataCopy(ub, gt, static_cast<int32_t>(kWin));
        AscendC::PipeBarrier<PIPE_ALL>();
        uint32_t chunk = kWin - mis;
        if (chunk > (n - done)) {
            chunk = n - done;
        }
        for (uint32_t i = 0; i < chunk; ++i) {
            ub.SetValue(static_cast<int32_t>(mis + i), src[done + i]);
        }
        AscendC::PipeBarrier<PIPE_ALL>();
        AscendC::DataCopy(gt, ub, static_cast<int32_t>(kWin));
        AscendC::PipeBarrier<PIPE_ALL>();
        done += chunk;
    }
}

__aicore__ inline void GmRead(uint8_t *dst, __gm__ uint8_t *src, uint32_t n)
{
    if (n == 0U) {
        return;
    }
    constexpr uint32_t kWin = 32U;
    AscendC::TPipe pipe;
    AscendC::TBuf<AscendC::TPosition::VECCALC> buf;
    pipe.InitBuffer(buf, kWin);
    AscendC::LocalTensor<uint8_t> ub = buf.Get<uint8_t>();
    uint32_t done = 0U;
    while (done < n) {
        const uint64_t addr = reinterpret_cast<uint64_t>(src + done);
        const uint32_t mis = static_cast<uint32_t>(addr & static_cast<uint64_t>(kWin - 1U));
        __gm__ uint8_t *win = (src + done) - mis;
        AscendC::GlobalTensor<uint8_t> gt;
        gt.SetGlobalBuffer(win, kWin);
        AscendC::PipeBarrier<PIPE_ALL>();
        AscendC::DataCopy(ub, gt, static_cast<int32_t>(kWin));
        AscendC::PipeBarrier<PIPE_ALL>();
        uint32_t chunk = kWin - mis;
        if (chunk > (n - done)) {
            chunk = n - done;
        }
        for (uint32_t i = 0; i < chunk; ++i) {
            dst[done + i] = ub.GetValue(static_cast<int32_t>(mis + i));
        }
        done += chunk;
    }
}

__aicore__ inline void GmFillZero(__gm__ uint8_t *dst, uint32_t n)
{
    if (n == 0U) {
        return;
    }
    constexpr uint32_t kWin = 32U;
    AscendC::TPipe pipe;
    AscendC::TBuf<AscendC::TPosition::VECCALC> buf;
    pipe.InitBuffer(buf, kWin);
    AscendC::LocalTensor<uint8_t> ub = buf.Get<uint8_t>();
    uint32_t done = 0U;
    while (done < n) {
        const uint64_t addr = reinterpret_cast<uint64_t>(dst + done);
        const uint32_t mis = static_cast<uint32_t>(addr & static_cast<uint64_t>(kWin - 1U));
        __gm__ uint8_t *win = (dst + done) - mis;
        AscendC::GlobalTensor<uint8_t> gt;
        gt.SetGlobalBuffer(win, kWin);
        AscendC::PipeBarrier<PIPE_ALL>();
        AscendC::DataCopy(ub, gt, static_cast<int32_t>(kWin));
        AscendC::PipeBarrier<PIPE_ALL>();
        uint32_t chunk = kWin - mis;
        if (chunk > (n - done)) {
            chunk = n - done;
        }
        for (uint32_t i = 0; i < chunk; ++i) {
            ub.SetValue(static_cast<int32_t>(mis + i), 0);
        }
        AscendC::PipeBarrier<PIPE_ALL>();
        AscendC::DataCopy(gt, ub, static_cast<int32_t>(kWin));
        AscendC::PipeBarrier<PIPE_ALL>();
        done += chunk;
    }
}

'''

RE_OLD_GM_WRITE = re.compile(
    r"__aicore__\s+inline\s+void\s+GmWrite\(__gm__\s+uint8_t\s+\*dst,\s*const\s+uint8_t\s+\*src,\s*uint32_t\s+n\)\s*\{.*?\n\}",
    re.S,
)
RE_OLD_GM_READ = re.compile(
    r"__aicore__\s+inline\s+void\s+GmRead\(uint8_t\s+\*dst,\s*__gm__\s+uint8_t\s+\*src,\s*uint32_t\s+n\)\s*\{.*?\n\}",
    re.S,
)
RE_OLD_GM_FILL = re.compile(
    r"__aicore__\s+inline\s+void\s+GmFillZero\(__gm__\s+uint8_t\s+\*dst,\s*uint32_t\s+n\)\s*\{.*?\n\}",
    re.S,
)


def install_helpers(text: str) -> str:
    """Remove any existing GmWrite/GmRead/GmFillZero and insert file-scope helpers after includes."""
    text = RE_OLD_GM_FILL.sub("", text)
    text = RE_OLD_GM_WRITE.sub("", text)
    text = RE_OLD_GM_READ.sub("", text)
    # Drop previous helper banner if re-run
    text = re.sub(
        r"/\* -{10,} \*/\n/\* 950PR GM I/O：.*?\n/\* -{10,} \*/\n"
        r"__aicore__ inline void GmWrite[\s\S]*?__aicore__ inline void GmFillZero[\s\S]*?\n\}\n\n",
        "",
        text,
        count=1,
    )
    if "950PR GM I/O：裸" in text:
        return text
    m = list(re.finditer(r"^#include[^\n]+\n", text, re.M))
    if not m:
        raise RuntimeError("no #include found")
    # also skip following blank lines and #if includes already consumed; insert after #include <cstdint> if present
    insert_at = m[-1].end()
    # if next lines are blank or another include-like, keep after block of blanks
    while insert_at < len(text) and text[insert_at] in "\r\n":
        insert_at += 1
    return text[:insert_at] + HELPERS + text[insert_at:]


def patch_scalar_loops(text: str) -> str:
    text = re.sub(
        r"for \(uint32_t i = 0; i < seedBytes; \+\+i\) \{\s*"
        r"seed3\[i\] = gKey\[i\];\s*\}",
        "GmRead(seed3, gKey, seedBytes);",
        text,
    )
    text = re.sub(
        r"for \(uint32_t i = 0; i < seedBytes; \+\+i\) \{\s*"
        r"seed3\[j\]\[i\] = tileKeys\[j\]\[i\];\s*\}",
        "GmRead(seed3[j], tileKeys[j], seedBytes);",
        text,
    )
    text = re.sub(
        r"for \(uint32_t i = 0; i < pkB; \+\+i\) \{\s*"
        r"gSig\[i\] = pk\[i\];\s*\}\s*"
        r"for \(uint32_t i = 0; i < skB; \+\+i\) \{\s*"
        r"gAux\[i\] = sk\[i\];\s*\}",
        "GmWrite(gSig, pk, pkB);\n    GmWrite(gAux, sk, skB);",
        text,
    )
    # SHA2 indent variant (more spaces)
    text = re.sub(
        r"for \(uint32_t i = 0; i < pkB; \+\+i\) \{\s*"
        r"gSig\[i\] = pk\[i\];\s*\}\s*"
        r"for \(uint32_t i = 0; i < skB; \+\+i\) \{\s*"
        r"gAux\[i\] = sk\[i\];\s*\}",
        "GmWrite(gSig, pk, pkB);\n        GmWrite(gAux, sk, skB);",
        text,
    )

    def wots_repl(m: re.Match) -> str:
        ns1 = m.group(1) or ""
        ns2 = m.group(2) or ns1
        return (
            f"GmWrite(gSig, wots, n);\n"
            f"        GmFillZero(gSig + n, {ns1}PkBytes(prm) - n);\n"
            f"        GmFillZero(gAux, {ns2}SkBytes(prm));"
        )

    text = re.sub(
        r"for \(uint32_t i = 0; i < n; \+\+i\) \{\s*"
        r"gSig\[i\] = wots\[i\];\s*\}\s*"
        r"for \(uint32_t i = n; i < ((?:\w+::)?)PkBytes\(prm\); \+\+i\) \{\s*"
        r"gSig\[i\] = 0;\s*\}\s*"
        r"for \(uint32_t i = 0; i < ((?:\w+::)?)SkBytes\(prm\); \+\+i\) \{\s*"
        r"gAux\[i\] = 0;\s*\}",
        wots_repl,
        text,
    )

    text = re.sub(
        r"for \(uint32_t i = 0; i < skB; \+\+i\) \{\s*"
        r"sk\[i\] = gKey\[i\];\s*\}",
        "GmRead(sk, gKey, skB);",
        text,
    )
    text = re.sub(
        r"for \(uint32_t i = 0; i < skB; \+\+i\) \{\s*"
        r"sk\[j\]\[i\] = tileKeys\[j\]\[i\];\s*\}",
        "GmRead(sk[j], tileKeys[j], skB);",
        text,
    )
    text = re.sub(
        r"for \(uint32_t i = 0; i < pkB; \+\+i\) \{\s*"
        r"pk\[i\] = gKey\[i\];\s*\}",
        "GmRead(pk, gKey, pkB);",
        text,
    )
    text = re.sub(
        r"for \(uint32_t i = 0; i < pkB; \+\+i\) \{\s*"
        r"pk\[j\]\[i\] = tileKeys\[j\]\[i\];\s*\}",
        "GmRead(pk[j], tileKeys[j], pkB);",
        text,
    )
    text = re.sub(
        r"for \(uint32_t i = 0; i < ml; \+\+i\) \{\s*"
        r"msg\[i\] = gAux\[i\];\s*\}",
        "GmRead(msg, gAux, ml);",
        text,
    )
    text = re.sub(
        r"for \(uint32_t i = 0; i < ml; \+\+i\) \{\s*"
        r"msg\[j\]\[i\] = tileAuxs\[j\]\[i\];\s*\}",
        "GmRead(msg[j], tileAuxs[j], ml);",
        text,
    )
    text = re.sub(
        r"for \(uint32_t i = 0; i < n; \+\+i\) \{\s*"
        r"addrnd\[i\] = gAux\[((?:\w+::)?)kMaxMsg \+ i\];\s*\}",
        r"GmRead(addrnd, gAux + \1kMaxMsg, n);",
        text,
    )
    text = re.sub(
        r"for \(uint32_t i = 0; i < n; \+\+i\) \{\s*"
        r"addrnd\[j\]\[i\] = tileAuxs\[j\]\[((?:\w+::)?)kMaxMsg \+ i\];\s*\}",
        r"GmRead(addrnd[j], tileAuxs[j] + \1kMaxMsg, n);",
        text,
    )

    batch_pk_sk = re.compile(
        r"for \(uint32_t i = 0; i < n; \+\+i\) \{\s*"
        r"tileSigs\[j\]\[i\] = ctxs\[j\]\.pk_seed\[i\];\s*"
        r"tileSigs\[j\]\[n \+ i\] = pkRoot\[j \* ((?:\w+::)?)kN \+ i\];\s*"
        r"\}\s*"
        r"for \(uint32_t i = 0; i < n; \+\+i\) \{\s*"
        r"tileAuxs\[j\]\[i\] = seed3\[j\]\[i\];\s*"
        r"tileAuxs\[j\]\[n \+ i\] = seed3\[j\]\[n \+ i\];\s*"
        r"tileAuxs\[j\]\[2U \* n \+ i\] = seed3\[j\]\[2U \* n \+ i\];\s*"
        r"tileAuxs\[j\]\[3U \* n \+ i\] = pkRoot\[j \* ((?:\w+::)?)kN \+ i\];\s*"
        r"\}",
        re.S,
    )

    def _batch_repl(m: re.Match) -> str:
        kn = m.group(1) or ""
        kn2 = m.group(2) or kn
        return (
            "{\n"
            "                uint8_t pkLoc[64];\n"
            "                uint8_t skLoc[128];\n"
            "                for (uint32_t i = 0; i < n; ++i) {\n"
            "                    pkLoc[i] = ctxs[j].pk_seed[i];\n"
            f"                    pkLoc[n + i] = pkRoot[j * {kn}kN + i];\n"
            "                    skLoc[i] = seed3[j][i];\n"
            "                    skLoc[n + i] = seed3[j][n + i];\n"
            "                    skLoc[2U * n + i] = seed3[j][2U * n + i];\n"
            f"                    skLoc[3U * n + i] = pkRoot[j * {kn2}kN + i];\n"
            "                }\n"
            "                GmWrite(tileSigs[j], pkLoc, pkB);\n"
            "                GmWrite(tileAuxs[j], skLoc, 4U * n);\n"
            "            }"
        )

    text = batch_pk_sk.sub(_batch_repl, text)

    text = re.sub(
        r"for \(uint32_t j = 0; j < K; \+\+j\) \{\s*"
        r"const uint8_t \*sec = secrets \+ \(j \* kTrees \+ i\) \* n;\s*"
        r"for \(uint32_t t = 0; t < n; \+\+t\) \{\s*"
        r"forsGm\[j\]\[off \+ t\] = sec\[t\];\s*"
        r"\}\s*"
        r"\}",
        "for (uint32_t j = 0; j < K; ++j) {\n"
        "            const uint8_t *sec = secrets + (j * kTrees + i) * n;\n"
        "            GmWrite(forsGm[j] + off, sec, n);\n"
        "        }",
        text,
    )
    text = re.sub(
        r"for \(uint32_t j = 0; j < K; \+\+j\) \{\s*"
        r"for \(uint32_t t = 0; t < n; \+\+t\) \{\s*"
        r"forsGm\[j\]\[off \+ t\] = nodeTmp\[j \* n \+ t\];\s*"
        r"\}\s*"
        r"\}",
        "for (uint32_t j = 0; j < K; ++j) {\n"
        "                GmWrite(forsGm[j] + off, nodeTmp + j * n, n);\n"
        "            }",
        text,
    )
    text = re.sub(
        r"for \(uint32_t t = 0; t < forsSz; \+\+t\) \{\s*"
        r"forsLocal\[t\] = forsGm\[j\]\[t\];\s*"
        r"\}",
        "GmRead(forsLocal, forsGm[j], forsSz);",
        text,
    )
    text = re.sub(
        r"for \(uint32_t t = 0; t < n; \+\+t\) \{\s*"
        r"m1\[t\] = forsGm\[j\]\[forsOff \+ t\];\s*"
        r"\}",
        "GmRead(m1, forsGm[j] + forsOff, n);",
        text,
    )
    text = re.sub(
        r"for \(uint32_t t = 0; t < n; \+\+t\) \{\s*"
        r"auth\[t\] = forsGm\[j\]\[forsOff \+ t\];\s*"
        r"\}",
        "GmRead(auth, forsGm[j] + forsOff, n);",
        text,
    )
    return text


def patch_leaf_shard_headers() -> int:
    """Keygen leaf-shard headers also scalar-write pk/sk."""
    n = 0
    for path in PROBE_SLH.glob("**/slh_keygen_leaf_shard.hpp"):
        raw = path.read_text(encoding="utf-8")
        if "GmWrite(gSig" in raw:
            continue
        text = raw
        text2 = re.sub(
            r"for \(uint32_t i = 0; i < seedBytes; \+\+i\) \{\s*"
            r"seed3\[i\] = gKey\[i\];\s*\}",
            "GmRead(seed3, gKey, seedBytes);",
            text,
        )
        text2 = re.sub(
            r"for \(uint32_t ii = 0; ii < pkB; \+\+ii\) \{\s*"
            r"gSig\[ii\] = pk\[ii\];\s*\}\s*"
            r"for \(uint32_t ii = 0; ii < skB; \+\+ii\) \{\s*"
            r"gAux\[ii\] = sk\[ii\];\s*\}",
            "GmWrite(gSig, pk, pkB);\n    GmWrite(gAux, sk, skB);",
            text2,
        )
        # also i-index variant
        text2 = re.sub(
            r"for \(uint32_t i = 0; i < pkLen; \+\+i\) \{\s*"
            r"gSig\[i\] = pk\[i\];\s*\}\s*"
            r"for \(uint32_t i = 0; i < skB; \+\+i\) \{\s*"
            r"gAux\[i\] = sk\[i\];\s*\}",
            "GmWrite(gSig, pk, pkLen);\n    GmWrite(gAux, sk, skB);",
            text2,
        )
        if text2 != raw:
            path.write_text(text2, encoding="utf-8")
            print("patched header", path.relative_to(PROBE_SLH.parent))
            n += 1
    return n


def patch_file(path: Path) -> bool:
    raw = path.read_text(encoding="utf-8")
    text = install_helpers(raw)
    text = patch_scalar_loops(text)
    # tidy double blank lines from removals
    text = re.sub(r"\n{3,}", "\n\n", text)
    if text != raw:
        path.write_text(text, encoding="utf-8")
        return True
    return False


def main() -> int:
    files = sorted(PROBE_SLH.glob("**/aiv_slh_*.cpp"))
    if not files:
        print("ERROR: no aiv_slh_*.cpp under", PROBE_SLH, file=sys.stderr)
        return 2
    n = 0
    for f in files:
        if patch_file(f):
            print("patched", f.relative_to(PROBE_SLH.parent))
            n += 1
        else:
            print("skip   ", f.relative_to(PROBE_SLH.parent))
    nh = patch_leaf_shard_headers()
    print(f"done: {n}/{len(files)} cpp + {nh} leaf-shard headers")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
