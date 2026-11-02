# ML-DSA Verify

`test.py` 测试完整 Verify 接口，`params.json` 设置三组参数、batch、预热和测量次数。

```bash
python3 test.py --list
python3 test.py --parameter 44 --output-dir /dev/shm/pqc-dsa-verify
```

省略 `--parameter` 时依次测试三组参数。可以用 `--batch`、`--warmups`、`--iterations` 覆盖默认设置。每个参数的日志和计时结果写入输出目录下的独立子目录。

| 参数 | Batch | 吞吐（次/秒） | 批调用均值（微秒） |
|---|---:|---:|---:|
| 44 | 4096 | 702,214 | 5832.977 |
| 65 | 4096 | 541,171 | 7568.778 |
| 87 | 4096 | 394,347 | 10386.780 |

专用源码在 `src/`，共用源码在 `../common/src/`，具体路径见 `build.json`。在包根目录使用 `python3 pqc.py build ML-DSA verify --list` 查看设备组件。

[使用说明](../../README.md)
