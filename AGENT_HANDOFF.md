# AGENT_HANDOFF

**日期**：2026-09-28  
**分支**：`main`（勿擅自开分支）

---

## ★ 实机结果（910B3 · 已记档）

详：[`qa/2026-09/2026-09-25-DSA-KeyGen与KEM满核实机.md`](qa/2026-09/2026-09-25-DSA-KeyGen与KEM满核实机.md)

| 项 | 结论 |
|----|------|
| DSA-87 KeyGen | ub/gm 正确性 PASS；ΣTD **2926.6 / 2287.2 µs** |
| KEM-1024 满核 | aiv≤40 / cube≤20 正确性 PASS；η≈0.99/0.96；ops/s **46.9k / 28.3k** |
| KEM-512/768 满核 | **探针已齐 · CPU MULTI_INST=2 PASS**；NPU 待同批上机 |

---

## ★ 下一刀（上机一批）

| 优先级 | 项 |
|--------|-----|
| **P0** | **满核 512+768+1024 同批测**（探针已齐） |
| P1 | ML-DSA-87 Sign/Verify：**先讨论再写**（本轮未动手） |
| — | 默认在 **main**；勿擅自开分支；测完勿挂 keepalive |

一键：

```bash
PARAMS="512 768 1024" bash scripts/cannlab/kem_fullchip_all_params_taskdur.sh
```

### 离线已备探针

| 参数 | aiv（≤40） | cube（≤20） | CPU×2 |
|------|------------|-------------|-------|
| 512 | `probe-f203-aiv-multi-inst-kem-keygen-k2` | `…-cube-…-k2` | PASS |
| 768 | `…-aiv-…-k3` | `…-cube-…-k3` | PASS |
| 1024 | `…-aiv-…`（无后缀） | `…-cube-…` | PASS（先前） |

注意：512 cube 多实例须 CBD η1=3 入口固定 `blockIdx=0`（与 1024 η2 同构修补），否则 AIC1+ 会被 P1b early-return 跳过。
