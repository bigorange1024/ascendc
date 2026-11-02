#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
将 Ascend 950 批处理 Host ELF 的 GLIBC_2.38 依赖降到 ≤2.35（Ubuntu 22.04）。

背景
----
预编译 Host（runtime.tar.gz）在较新 glibc 头下编译，``std::strtol`` 被重定向为
``__isoc23_strtol@GLIBC_2.38``。设备侧 ``.so`` 最高只需 GLIBC_2.34；真正阻塞
HiDevLab 22.04 的只有 Host ELF 里这一两个符号。

本脚本（stdlib only）对 **已链接的 Host 可执行文件** 做结构内重绑：

1. 把未定义符号 ``__isoc23_strtol`` / ``__isoc23_strtoul`` 的 ``st_name`` 挪到
   同一 dynstr 条目内的 ``strtol`` / ``strtoul`` 后缀（``__isoc23_`` 长 9）；
2. 将其 ``.gnu.version`` 索引改到已有的 ``GLIBC_2.2.5``；
3. 把 vernaux 名 ``GLIBC_2.38`` 同长度改成 ``GLIBC_2.34``，并更新 ``vna_hash``，
   避免 VERNEED 仍要求 libc 提供 2.38 节点。

不修改设备 ``.so``、不改 Host 业务语义（env 整型解析仍走经典 strtol）。
不声称「从源码重编」；完整 Host CMake 仍需上游。目标机已是 glibc≥2.38 时 no-op。

用法
----
  python3 scripts/ascend950/host_glibc235_rebind.py path/to/host_elf [...]
  python3 scripts/ascend950/host_glibc235_rebind.py --check path/to/host_elf
  # 返回码：0=已兼容或已修补；1=失败；2=仍需 GLIBC>2.35（check 模式）
"""
from __future__ import annotations

import argparse
import struct
import sys
from pathlib import Path
from typing import Dict, List, Optional, Tuple


def _u16(b: bytes | bytearray, o: int) -> int:
    return struct.unpack_from("<H", b, o)[0]


def _u32(b: bytes | bytearray, o: int) -> int:
    return struct.unpack_from("<I", b, o)[0]


def _u64(b: bytes | bytearray, o: int) -> int:
    return struct.unpack_from("<Q", b, o)[0]


def _w16(b: bytearray, o: int, v: int) -> None:
    struct.pack_into("<H", b, o, v)


def _w32(b: bytearray, o: int, v: int) -> None:
    struct.pack_into("<I", b, o, v)


def _elf_hash(name: bytes) -> int:
    """SysV ELF hash（vernaux.vna_hash）。"""
    h = 0
    for c in name:
        h = (h << 4) + c
        g = h & 0xF0000000
        if g:
            h ^= g >> 24
        h &= ~g
    return h & 0xFFFFFFFF


def _sections(data: bytearray) -> Dict[str, dict]:
    if data[:4] != b"\x7fELF":
        raise ValueError("not ELF")
    if data[4] != 2 or data[5] != 1:
        raise ValueError("only ELF64 little-endian supported")
    e_shoff = _u64(data, 40)
    e_shentsize = _u16(data, 58)
    e_shnum = _u16(data, 60)
    e_shstrndx = _u16(data, 62)
    shstr_off = _u64(data, e_shoff + e_shstrndx * e_shentsize + 24)
    out: Dict[str, dict] = {}
    for i in range(e_shnum):
        base = e_shoff + i * e_shentsize
        name_off = _u32(data, base)
        name = bytes(data[shstr_off + name_off :]).split(b"\0", 1)[0].decode("ascii", "replace")
        out[name] = {
            "index": i,
            "hdr": base,
            "type": _u32(data, base + 4),
            "offset": _u64(data, base + 24),
            "size": _u64(data, base + 32),
            "link": _u32(data, base + 40),
            "entsize": _u64(data, base + 56),
        }
    return out


def _dynstr_find_exact(dynstr: bytes, needle: bytes) -> List[int]:
    """Find offsets of exact C-string entries（排除子串命中）。"""
    hits: List[int] = []
    start = 0
    while True:
        j = dynstr.find(needle + b"\0", start)
        if j < 0:
            break
        if j == 0 or dynstr[j - 1] == 0:
            hits.append(j)
        start = j + 1
    return hits


def _parse_verneed(data: bytearray, ver_r: dict, dynstr: bytes) -> List[dict]:
    entries: List[dict] = []
    off = ver_r["offset"]
    end = off + ver_r["size"]
    while off + 16 <= end:
        vn_version = _u16(data, off)
        vn_cnt = _u16(data, off + 2)
        vn_file = _u32(data, off + 4)
        vn_aux = _u32(data, off + 8)
        vn_next = _u32(data, off + 12)
        if vn_version != 1:
            break
        file_name = dynstr[vn_file:].split(b"\0", 1)[0]
        aux = off + vn_aux
        for _ in range(vn_cnt):
            vna_other = _u16(data, aux + 6)
            vna_name = _u32(data, aux + 8)
            vna_next = _u32(data, aux + 12)
            name = dynstr[vna_name:].split(b"\0", 1)[0]
            entries.append(
                {
                    "file": file_name,
                    "name": name,
                    "name_off": vna_name,
                    "other": vna_other,
                    "aux_off": aux,
                }
            )
            if vna_next == 0:
                break
            aux += vna_next
        if vn_next == 0:
            break
        off += vn_next
    return entries


def _glibc_tuple(v: str) -> Tuple[int, ...]:
    return tuple(int(x) for x in v.split("_", 1)[1].split("."))


def max_glibc_version(path: Path) -> Tuple[Optional[str], List[str]]:
    data = bytearray(path.read_bytes())
    sec = _sections(data)
    if ".dynstr" not in sec:
        return None, []
    dynstr = bytes(data[sec[".dynstr"]["offset"] : sec[".dynstr"]["offset"] + sec[".dynstr"]["size"]])
    versions: List[str] = []
    idx = 0
    while True:
        j = dynstr.find(b"GLIBC_", idx)
        if j < 0:
            break
        if j == 0 or dynstr[j - 1] == 0:
            s = dynstr[j:].split(b"\0", 1)[0].decode()
            if s.startswith("GLIBC_"):
                versions.append(s)
        idx = j + 1
    if not versions:
        return None, []
    uniq = sorted(set(versions), key=_glibc_tuple)
    return uniq[-1], uniq


def needs_rebind(path: Path) -> bool:
    max_v, _ = max_glibc_version(path)
    if max_v is None:
        return False
    return _glibc_tuple(max_v) > (2, 35)


def rebind_elf(path: Path, *, dry_run: bool = False) -> dict:
    """Patch one Host ELF in place（除非 dry_run）。"""
    data = bytearray(path.read_bytes())
    sec = _sections(data)
    for name in (".dynsym", ".dynstr", ".gnu.version", ".gnu.version_r"):
        if name not in sec:
            raise ValueError(f"{path}: missing section {name}")

    dynstr_sec = sec[".dynstr"]
    dynsym_sec = sec[".dynsym"]
    vers_sec = sec[".gnu.version"]
    verr_sec = sec[".gnu.version_r"]

    dynstr_off = dynstr_sec["offset"]
    dynstr = bytes(data[dynstr_off : dynstr_off + dynstr_sec["size"]])
    vernaux = _parse_verneed(data, verr_sec, dynstr)

    glibc225 = next((v for v in vernaux if v["name"] == b"GLIBC_2.2.5"), None)
    glibc238 = next((v for v in vernaux if v["name"] == b"GLIBC_2.38"), None)
    if glibc225 is None:
        raise ValueError(f"{path}: no GLIBC_2.2.5 vernaux (unexpected Host)")

    report: dict = {
        "path": str(path),
        "retargeted": [],
        "renamed_verneed": None,
        "changed": False,
        "dry_run": dry_run,
    }

    isoc_names = (b"__isoc23_strtol", b"__isoc23_strtoul")
    if glibc238 is None and not any(_dynstr_find_exact(dynstr, s) for s in isoc_names):
        report["message"] = "already without GLIBC_2.38 / __isoc23_*"
        return report

    prefix = b"__isoc23_"

    def classic_offset(classic: bytes, isoc: bytes) -> int:
        if not isoc.startswith(prefix) or isoc[len(prefix) :] != classic:
            raise ValueError(f"unexpected isoc/classic pair {isoc!r}/{classic!r}")
        hits = _dynstr_find_exact(dynstr, isoc)
        if not hits:
            raise ValueError(f"{path}: missing {isoc.decode()} in .dynstr")
        # 同一字符串内的 classic 后缀；不破坏可能已指向该后缀的其它 dynsym。
        return hits[0] + len(prefix)

    wanted: Dict[bytes, Tuple[bytes, int]] = {}
    if _dynstr_find_exact(dynstr, b"__isoc23_strtol"):
        wanted[b"__isoc23_strtol"] = (b"strtol", classic_offset(b"strtol", b"__isoc23_strtol"))
    if _dynstr_find_exact(dynstr, b"__isoc23_strtoul"):
        wanted[b"__isoc23_strtoul"] = (b"strtoul", classic_offset(b"strtoul", b"__isoc23_strtoul"))

    entsz = dynsym_sec["entsize"] or 24
    nsym = dynsym_sec["size"] // entsz
    for i in range(nsym):
        sym_off = dynsym_sec["offset"] + i * entsz
        st_name = _u32(data, sym_off)
        name = dynstr[st_name:].split(b"\0", 1)[0]
        spec = wanted.get(name)
        if not spec:
            continue
        classic, classic_off = spec
        ver_off = vers_sec["offset"] + i * 2
        old_ver = _u16(data, ver_off)
        new_ver = glibc225["other"]
        if not dry_run:
            _w32(data, sym_off, classic_off)
            _w16(data, ver_off, new_ver)
        report["retargeted"].append(
            {
                "sym_index": i,
                "from": name.decode(),
                "to": classic.decode(),
                "name_off": f"{st_name}→{classic_off}",
                "ver": f"{old_ver}→{new_ver}",
            }
        )

    # VERNEED 仍列出 GLIBC_2.38 时，即使无符号引用也会在 22.04 上被拒绝。
    if glibc238 is not None:
        old, new = b"GLIBC_2.38", b"GLIBC_2.34"
        assert len(old) == len(new)
        if not dry_run:
            data[
                dynstr_off + glibc238["name_off"] : dynstr_off + glibc238["name_off"] + len(old)
            ] = new
            _w32(data, glibc238["aux_off"] + 0, _elf_hash(new))
        report["renamed_verneed"] = f"{old.decode()}→{new.decode()} (hash updated)"

    report["changed"] = bool(report["retargeted"] or report["renamed_verneed"])
    if dry_run:
        report["message"] = "dry-run only"
        return report
    if report["changed"]:
        path.write_bytes(data)
        path.chmod(path.stat().st_mode | 0o111)

    max_v, all_v = max_glibc_version(path)
    report["max_glibc_after"] = max_v
    report["glibc_versions_after"] = all_v
    bad = [v for v in all_v if _glibc_tuple(v) > (2, 35)]
    if bad:
        raise RuntimeError(f"{path}: still has {bad}")
    return report


def main(argv: Optional[List[str]] = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("paths", nargs="+", type=Path, help="Host ELF path(s)")
    ap.add_argument("--check", action="store_true", help="only check; exit 2 if needs GLIBC>2.35")
    ap.add_argument("--dry-run", action="store_true", help="analyze / plan without writing")
    ap.add_argument("--quiet", action="store_true")
    args = ap.parse_args(argv)

    exit_code = 0
    for path in args.paths:
        if not path.is_file():
            print(f"ERROR: not a file: {path}", file=sys.stderr)
            exit_code = 1
            continue
        max_v, all_v = max_glibc_version(path)
        if args.check:
            need = needs_rebind(path)
            if not args.quiet:
                print(f"{path}: max={max_v} versions={all_v} needs_rebind={need}")
            if need:
                exit_code = 2
            continue
        try:
            if not needs_rebind(path) and not args.dry_run:
                if not args.quiet:
                    print(f"{path}: OK (max {max_v})")
                continue
            report = rebind_elf(path, dry_run=args.dry_run)
            if not args.quiet:
                print(report)
        except Exception as exc:  # noqa: BLE001 — CLI boundary
            print(f"ERROR: {path}: {exc}", file=sys.stderr)
            exit_code = 1
    return exit_code


if __name__ == "__main__":
    sys.exit(main())
