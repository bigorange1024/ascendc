#!/usr/bin/env python3
"""校验工程推理图谱：仅委托 thirdparty/reasoning-graph-skill 的 rg_validate。

禁止自研/拓扑 fallback：skill 缺失则硬失败（exit 2），不得「凑合绿」。
"""
from __future__ import annotations

import argparse
import importlib.util
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parents[1]
SKILL_VALIDATE = REPO / "thirdparty/reasoning-graph-skill/scripts/rg_validate.py"


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument(
        "--yaml",
        default=str(REPO / "docs/rg-ascendc-engineering.yaml"),
        help="推理图谱 yaml",
    )
    args = ap.parse_args()
    yaml_path = Path(args.yaml)
    if not SKILL_VALIDATE.is_file():
        print(
            "ERROR: 禁止自研图谱校验。未找到 reasoning-graph-skill。\n"
            f"  期望: {SKILL_VALIDATE}\n"
            "  安装: 见 docs/engineering/thirdparty-本地依赖.md（unzip Drive zip）\n"
            "  或: curl Drive id 16TwSu0JPFqL7eVUAAa9CURpmBq8kj0Cp → "
            "thirdparty/reasoning-graph-skill-master.zip 后解压。\n"
            "  能力积累/出图必须走该 skill；formal-method 仅配合，不得替代。",
            file=sys.stderr,
        )
        return 2

    spec = importlib.util.spec_from_file_location("rg_validate", SKILL_VALIDATE)
    mod = importlib.util.module_from_spec(spec)
    assert spec.loader is not None
    spec.loader.exec_module(mod)
    sys.argv = ["rg_validate.py", "--yaml", str(yaml_path)]
    return int(mod.main())


if __name__ == "__main__":
    raise SystemExit(main())
