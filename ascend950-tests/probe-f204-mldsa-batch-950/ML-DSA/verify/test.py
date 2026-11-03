# -*- coding: utf-8 -*-
"""流程级 test 入口：转到 _common.workflow.test_main（读本目录 params.json）。"""
from pathlib import Path
import sys

sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "_common"))
from workflow import test_main

if __name__ == "__main__":
    raise SystemExit(test_main(Path(__file__).resolve().parent))
