# -*- coding: utf-8 -*-
"""本流程薄入口：把流程目录交给 workflow.test_main（与 pqc.py test 等价）。"""
from pathlib import Path
import sys
sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / '_common'))
from workflow import test_main
if __name__ == '__main__':
    raise SystemExit(test_main(Path(__file__).resolve().parent))
