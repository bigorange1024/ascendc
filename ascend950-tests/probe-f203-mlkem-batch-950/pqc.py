# -*- coding: utf-8 -*-
"""
Ascend 950 批处理 ML-KEM 探针 CLI 入口。

作用：
  将仓库根下本探针目录挂到 `_common`，再转交 workflow.main()。
  本探针树仅含 ML-KEM/，FAMILIES 自动只暴露 KEM 三流程。

典型用法（须先 source scripts/ascend950/use-cann91.sh 或真机 9.1 set_env）：
  python3 pqc.py list
  python3 pqc.py check [--prepare-all]
  python3 pqc.py test ML-KEM encaps --parameter 768 --batch 8
  python3 pqc.py build ML-KEM encaps --component main --cann "$ASCEND_HOME_PATH" --output-dir ./build/xxx

勿与 910 examples/stable 晋级路径混用；Host 执行需要 Ascend 950 NPU。
"""
from pathlib import Path
import sys

sys.dont_write_bytecode = True
# 保证从任意 cwd 调用都能找到探针内 _common（workflow / execute）
sys.path.insert(0, str(Path(__file__).resolve().parent / '_common'))
from workflow import main

if __name__ == '__main__':
    raise SystemExit(main())
