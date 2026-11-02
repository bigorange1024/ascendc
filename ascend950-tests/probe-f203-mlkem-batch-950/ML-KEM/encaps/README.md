# ML-KEM Encaps

`test.py` 测试完整 Encaps 接口，`params.json` 设置三组参数、batch、预热和测量次数。

```bash
python3 test.py --list
python3 test.py --parameter 512 --output-dir /dev/shm/pqc-kem-encaps
```

省略 `--parameter` 时依次测试三组参数。可以用 `--batch`、`--warmups`、`--iterations` 覆盖默认设置。每个参数的日志和计时结果写入输出目录下的独立子目录。

| 参数 | Batch | 吞吐（次/秒） | 批调用均值（微秒） |
|---|---:|---:|---:|
| 512 | 3584 | 2,381,104 | 1505.184 |
| 768 | 3584 | 1,608,848 | 2227.682 |
| 1024 | 3584 | 1,263,050 | 2837.576 |

专用源码在 `src/`，共用源码在 `../common/src/`，具体路径见 `build.json`。在包根目录使用 `python3 pqc.py build ML-KEM encaps --list` 查看设备组件。

[使用说明](../../README.md)
