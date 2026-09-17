#!/usr/bin/env bash
# Refresh MATRIX.md from results.tsv + live.txt
set -euo pipefail
OUT=qa/artifacts/ops12-derive-512-768/sim
TSV=$OUT/results.tsv
LIVE=$OUT/live.txt
MAT=$OUT/MATRIX.md

python3 - <<'PY'
from pathlib import Path
from datetime import datetime, timezone

out = Path("qa/artifacts/ops12-derive-512-768/sim")
tsv = out / "results.tsv"
live = out / "live.txt"
mat = out / "MATRIX.md"

ops = [
    ("768", "aiv", "pke-keygen"),
    ("768", "aiv", "pke-encrypt"),
    ("768", "aiv", "pke-decrypt"),
    ("768", "aiv", "kem-keygen"),
    ("768", "aiv", "kem-encaps"),
    ("768", "aiv", "kem-decaps"),
    ("768", "cube", "pke-keygen"),
    ("768", "cube", "pke-encrypt"),
    ("768", "cube", "pke-decrypt"),
    ("768", "cube", "kem-keygen"),
    ("768", "cube", "kem-encaps"),
    ("768", "cube", "kem-decaps"),
    ("512", "aiv", "pke-keygen"),
    ("512", "aiv", "pke-encrypt"),
    ("512", "aiv", "pke-decrypt"),
    ("512", "aiv", "kem-keygen"),
    ("512", "aiv", "kem-encaps"),
    ("512", "aiv", "kem-decaps"),
    ("512", "cube", "pke-keygen"),
    ("512", "cube", "pke-encrypt"),
    ("512", "cube", "pke-decrypt"),
    ("512", "cube", "kem-keygen"),
    ("512", "cube", "kem-encaps"),
    ("512", "cube", "kem-decaps"),
]

rows = {}
if tsv.exists():
    for line in tsv.read_text().splitlines()[1:]:
        p = line.split("\t")
        if len(p) >= 5:
            rows[(p[0], p[1], p[2])] = p

current = ""
if live.exists():
    for line in live.read_text().splitlines():
        if line.startswith("[START]"):
            current = line.split()[1]
        elif line.startswith("[DONE]") and current and line.split()[1] == current:
            current = ""

ok = sum(1 for v in rows.values() if v[3] == "PASS" and v[4] == "PASS")
fail = sum(1 for v in rows.values() if v[3] == "FAIL" or v[4] == "FAIL")
now = datetime.now(timezone.utc).strftime("%H:%M:%SZ")

lines = [
    "# incubating Ops12 512/768 SIM Part A 进度",
    "",
    f"更新：{now} · pass_both={ok}/24 · fail={fail} · running=`{current or '-'}`",
    "",
    "门禁：每算子 `cpu` + `SIM_DIRECT=1 sim`；liboqs max=0。",
    "Runner：`run_part_a.sh`（tmux `sim-ops12-512-768`）。",
    "",
    "| 参数 | 路线 | 算子 | CPU | SIM | tick | 备注 |",
    "|------|------|------|-----|-----|------|------|",
]
for p, r, o in ops:
    tag = f"{p}-{r}-{o}"
    if (p, r, o) in rows:
        v = rows[(p, r, o)]
        tick = v[5] if len(v) > 5 else ""
        note = v[6] if len(v) > 6 else ""
        lines.append(f"| {p} | {r} | {o} | {v[3]} | {v[4]} | {tick} | {note} |")
    elif tag == current:
        lines.append(f"| {p} | {r} | {o} | … | … | | running |")
    else:
        lines.append(f"| {p} | {r} | {o} | — | — | | |")

lines += ["", "实时：`live.txt` / `results.tsv`。", ""]
mat.write_text("\n".join(lines))
print(f"MATRIX refreshed pass_both={ok}/24 fail={fail} running={current or '-'}")
PY
