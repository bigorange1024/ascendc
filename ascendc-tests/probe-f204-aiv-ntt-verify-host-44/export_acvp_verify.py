#!/usr/bin/env python3
"""Export ACVP ML-DSA-44 Verify_internal vectors (internal · externalMu=false · tg8)."""
import json
import sys
from pathlib import Path

ACVP = (
    Path(__file__).resolve().parents[2]
    / "thirdparty/liboqs/tests/ACVP_Vectors/ML-DSA-sigVer-FIPS204/internalProjection.json"
)


def main() -> int:
    out_path = Path(sys.argv[1] if len(sys.argv) > 1 else "vectors_verify_internal_44.txt")
    data = json.loads(ACVP.read_text(encoding="utf-8"))
    n = 0
    n_pass = 0
    n_fail = 0
    lines = []
    for tg in data["testGroups"]:
        if tg.get("parameterSet") != "ML-DSA-44":
            continue
        if tg.get("signatureInterface") != "internal":
            continue
        if tg.get("externalMu") is True:
            continue
        for t in tg["tests"]:
            passed = bool(t.get("testPassed", False))
            pk = t["pk"]
            msg = t["message"]
            sig = t["signature"]
            expect = 1 if passed else 0
            lines.append(f"VEC {tg['tgId']} {t['tcId']} {len(msg)//2} {expect}")
            lines.append(f"PK {pk}")
            lines.append(f"MSG {msg}")
            lines.append(f"SIG {sig}")
            n += 1
            if passed:
                n_pass += 1
            else:
                n_fail += 1
    out_path.write_text("\n".join(lines) + "\n", encoding="utf-8")
    print(f"wrote {n} vectors (pass={n_pass} fail={n_fail}) -> {out_path}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
