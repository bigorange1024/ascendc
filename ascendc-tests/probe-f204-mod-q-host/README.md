# probe-f204-mod-q-host

**能力**：`C-DSA-MOD-Q`（formal-method Probe）  
**范围**：Host / CPU 标量 Z_q（q=8380417）；**无** AscendC kernel、**无** `examples/`  
**共享库**：[`library/shared/f204_mod_q/`](../../library/shared/f204_mod_q/)

## 跑

```bash
bash run.sh
```

依赖：`g++`、`python3`（不需要 CANN / liboqs）。

## 验收

| 项 | 期望 |
|----|------|
| `golden_mod_q.py` | PASS |
| `test_mod_q_host` | PASS（freeze / montgomery / fqmul / add / sub） |

设备向量 Barrett / AscendC 孪生：**未**含本探针；见 `docs/notes/F204-ML-DSA-Zq-算术探针设计.md`。
