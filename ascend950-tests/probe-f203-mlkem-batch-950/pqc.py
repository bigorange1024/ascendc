# -*- coding: utf-8 -*-
"""
Ascend 950 批处理探针 CLI 入口（本树自包含）。

职责：
  - 把探针目录下 `_common/` 挂到 sys.path，转交 workflow.main()
  - 不实现业务；list/check/test/build 全在 workflow / execute

与 910 的区别：
  - 这里是「一次 Host API 吞 B 个独立请求」的批吞吐路径
  - 不是 examples/stable 的 MULTI_INST / aiv-ntt-shard 单用例分片

用法：先 source CANN 9.1，再 `python3 pqc.py test <Family> <flow> --parameter … --batch …`
"""
from pathlib import Path
import sys

sys.dont_write_bytecode = True
# 保证从任意 cwd 调用都能找到探针内 _common（workflow / execute）
sys.path.insert(0, str(Path(__file__).resolve().parent / '_common'))
from workflow import main

if __name__ == '__main__':
    raise SystemExit(main())
