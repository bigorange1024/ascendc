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

## ★ 现行焦点：ML-DSA-87 Sign_internal（aiv-ntt）

| 项 | 路径 / 状态 |
|----|-------------|
| 边界拍板 | NPU=`Sign_internal`；Host=Alg.2（`ctx→M'`+`rnd`） |
| 知识 | [`docs/notes/F204-ML-DSA-Sign_internal-边界与业界实践.md`](docs/notes/F204-ML-DSA-Sign_internal-边界与业界实践.md) |
| 方案 | [`docs/notes/F204-ML-DSA-87-Sign_internal-aiv-ntt实现方案.md`](docs/notes/F204-ML-DSA-87-Sign_internal-aiv-ntt实现方案.md) |
| CT | [`T-MLDSA-87-SIGN`](docs/specs/closure-tables/T-MLDSA-87-SIGN.yaml) · `DENIED` · **Probe `C-DSA-ROUNDING`** |
| 自动驾驶 | [`docs/notes/F204-ML-DSA-87-Sign-自动驾驶协议.md`](docs/notes/F204-ML-DSA-87-Sign-自动驾驶协议.md)（实现→验收 subagent→下一刀） |
| CG | Sign 积木 candidate；`PENDING_CERT` 2026-09-28 节 |

用户说「按 SIGN 自动驾驶协议推进」即开环；`/pause-sign-auto` 暂停。  
下一刀写码（whitelist）：Host `C-DSA-ROUNDING` → 独立 stage-gate 验收 → 自动建议 `C-DSA-PACK-SIG`。  
**禁** `examples/`；**勿 push** 除非明示；**不催**升 Γ。

---

## ★ 旁路：KEM 满核上机（可同批）

| 优先级 | 项 |
|--------|-----|
| P0 上机 | **满核 512+768+1024**（探针已齐） |
| — | 默认在 **main**；测完勿挂 keepalive |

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
