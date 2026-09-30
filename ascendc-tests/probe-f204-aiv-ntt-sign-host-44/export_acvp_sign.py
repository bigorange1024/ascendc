#!/usr/bin/env python3
"""Export ACVP ML-DSA-44 Sign_internal vectors (tg 8 det + tg 20 hedged)."""
import json
import sys
from pathlib import Path

ACVP = Path(__file__).resolve().parents[2] / "thirdparty/liboqs/tests/ACVP_Vectors/ML-DSA-sigGen-FIPS204/internalProjection.json"


def main() -> int:
    out_path = Path(sys.argv[1] if len(sys.argv) > 1 else "vectors_sign_internal_44.txt")
    data = json.loads(ACVP.read_text(encoding="utf-8"))
    n = 0
    lines = []
    for tg in data["testGroups"]:
        if tg.get("parameterSet") != "ML-DSA-44":
            continue
        if tg.get("signatureInterface") != "internal":
            continue
        if tg.get("externalMu") is True:
            continue
        det = bool(tg.get("deterministic", False))
        for t in tg["tests"]:
            sk = t["sk"]
            msg = t["message"]
            sig = t["signature"]
            rnd = t.get("rnd", "00" * 32) if not det else "00" * 32
            if det:
                rnd = "00" * 32
            lines.append(f"VEC {tg['tgId']} {t['tcId']} {len(msg)//2}")
            lines.append(f"SK {sk}")
            lines.append(f"RND {rnd}")
            lines.append(f"MSG {msg}")
            lines.append(f"SIG {sig}")
            n += 1
    out_path.write_text("\n".join(lines) + "\n", encoding="utf-8")
    print(f"wrote {n} vectors -> {out_path}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
