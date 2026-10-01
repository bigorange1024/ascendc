# ML-DSA incubating → stable 晋级门禁（aiv-ntt · 44/65/87）

**口径**：与 KEM 办公室回归同精神——**先 liboqs 同 I/O 闭环，再谈 `#交付#`**。  
**SIM**：Sign CAModel 单次可达 ~30min，**不作默认门禁**；真机 NPU 替代。

## 已齐（2026-10-01 Cloud CPU）

| 项 | 证据 |
|----|------|
| liboqs 黑盒 | `scripts/liboqs_mldsa_ref`（ACVP KeyGen 44/65/87 + Sign-87 det 一致） |
| CPU RT N=1 ×3 urandom | 87/65/44 全 PASS（KG→Sign→VFY accept+reject） |
| CPU RT MULTI_INST=2 | 87/65/44 全 PASS |
| 吞吐脚手架 | incubating `MULTI_INST`×`RUN_ITERS` 已落盘；历史 NPU 吞吐已测（非本门禁） |

入口：

```bash
MLDSA_PARAMS="87 65 44" CPU_TRIALS=3 SIM_TRIALS=0 \
  bash scripts/incubating_mldsa_liboqs_roundtrip.sh
MULTI_INST=2 MLDSA_PARAMS="87 65 44" CPU_TRIALS=1 SIM_TRIALS=0 \
  bash scripts/incubating_mldsa_liboqs_roundtrip.sh
```

## 待齐（真机）

| 项 | 入口 | 状态 |
|----|------|------|
| **NPU × liboqs RT** | `MLDSA_PARAMS="87 65 44" NPU_TRIALS=1 bash scripts/cannlab/run_mldsa_liboqs_rt_from_agent.sh` | **阻塞：机 offline** |

NPU 绿后才复制 `exp-*` → `examples/stable/.../stable-*`（44/65 尚无 stable；87 已有 stable，本轮是 incubating 正确性闭环补强）。

## 明确不做 / 缓做

- **默认 SIM RT**：超时成本过高；仅排障时手工抬 `KERNEL_COMPUTE_BUDGET_SEC`。
- **N=40 正确性对拍**：吞吐已用；正确性以 N=1 + 小 N（2）+ 随机 trial 为主。
- **改业务核冒充对拍**：禁。

## 无 NPU 时仍可做

1. 补 44/65 `*-baseline-registry.md`（对齐 87 表，登记 liboqs RT 为 golden 来源）。  
2. 刷新 incubating `STATUS.md` / `INDEX.md`（写明 liboqs CPU 绿、NPU 待）。  
3. 可选 CPU 加压：`CPU_TRIALS=10` 或 `MULTI_INST=8`（安心感，非硬门禁）。  
4. 预写 stable 晋级脚本骨架（仅路径/复制清单，**不执行** `#交付#`）。  
5. qa 日记录与 AGENTS 入口保持同步。
