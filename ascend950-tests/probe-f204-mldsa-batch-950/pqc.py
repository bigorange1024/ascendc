# -*- coding: utf-8 -*-
"""
Ascend 950 批处理 ML-DSA 探针 CLI 入口。

作用：
  将本探针 `_common` 入 path，转交 workflow.main()。
  本树仅含 ML-DSA/，暴露 keygen / sign / verify。

典型用法：
  python3 pqc.py list
  python3 pqc.py check [--prepare-all]
  python3 pqc.py test ML-DSA sign --parameter 65 --batch 8
  python3 pqc.py build ML-DSA sign --component main --cann "$ASCEND_HOME_PATH" --output-dir ./build/xxx

与姊妹探针 probe-f203 共用同一套 _common 逻辑；仅算法树不同。
"""
from pathlib import Path
import sys

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent / '_common'))
from workflow import main

if __name__ == '__main__':
    raise SystemExit(main())
