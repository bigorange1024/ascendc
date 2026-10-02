# ML-DSA incubating → stable 晋级门禁（aiv-ntt · 44/65/87）

**口径**：与 KEM 办公室回归同精神——**先 liboqs 同 I/O 闭环，再谈 `#交付#` / 真机交付叙事**。  
**SIM**：Sign CAModel 贵；**不作默认门禁**，已有 Cloud 旁证可引用。  
**现行晋级计划（44/65）**：[`docs/notes/F204-ML-DSA-44-65-stable晋级计划.md`](../notes/F204-ML-DSA-44-65-stable晋级计划.md)（**先文档 → 代码 → 测试；禁擅自 push**）。

## 已齐

### CPU（2026-10-01）

| 项 | 证据 |
|----|------|
| liboqs 黑盒 | `scripts/liboqs_mldsa_ref`（ACVP KeyGen 44/65/87 + Sign-87 det 一致） |
| CPU RT N=1 ×3 urandom | 87/65/44 全 PASS（KG→Sign→VFY accept+reject） |
| CPU RT MULTI_INST=2 | 87/65/44 全 PASS |

### SIM liboqs RT（2026-10-02 Cloud · 旁证）

| 项 | 证据 |
|----|------|
| SIM MI=1 | 44/65/87 全 PASS |
| SIM MI=2 | 44/65/87 全 PASS（含 reject）；修 pk/sk/ok Local+DataCopy 后 |
| 工件 | `/opt/cursor/artifacts/mldsa_liboqs_rt_sim/` |

写出类：[`AscendC-MULTI_INST-标量GM写丢32B-知识库.md`](../notes/AscendC-MULTI_INST-标量GM写丢32B-知识库.md) · `D-HOST-GM-LOCAL-DATACOPY`。

```bash
MLDSA_PARAMS="87 65 44" CPU_TRIALS=3 SIM_TRIALS=0 \
  bash scripts/incubating_mldsa_liboqs_roundtrip.sh
MULTI_INST=2 MLDSA_PARAMS="87 65 44" CPU_TRIALS=1 SIM_TRIALS=0 \
  bash scripts/incubating_mldsa_liboqs_roundtrip.sh
```

## stable 树状态

| 参数组 | stable 三算子树 | 写出面（pk/sk/ok） | stable CPU liboqs RT | NPU liboqs RT |
|--------|-----------------|-------------------|----------------------|---------------|
| 87 | **已有** | 2026-10-02 已回灌 sk/ok | PASS | 历史有；本轮国庆无卡 |
| 44 | **已落** `examples/stable/ml-dsa/ml-dsa-44/aiv-ntt/stable-*` | 原样带走 pk/sk/ok Local+DataCopy | **PASS** MI=1/2 + reject（2026-10-02） | 待 |
| 65 | **已落** `examples/stable/ml-dsa/ml-dsa-65/aiv-ntt/stable-*` | 同上 | **PASS** MI=1/2 + reject（2026-10-02） | 待 |

工件：`/opt/cursor/artifacts/mldsa_stable_44_65_rt/` · 计划：[`F204-ML-DSA-44-65-stable晋级计划.md`](../notes/F204-ML-DSA-44-65-stable晋级计划.md)。  
**git**：已推送 `main`（`c04c541a` docs · `d248774c` stable-44/65）。

## 待齐（真机叙事）

| 项 | 入口 | 状态 |
|----|------|------|
| **NPU × liboqs RT** | `scripts/cannlab/run_mldsa_liboqs_rt_from_agent.sh` | **阻塞：无卡** |

无 NPU **允许**：按晋级计划复制 44/65 → `stable-*` + **CPU** RT 验收（用户 2026-10-02 授权推进）。  
无 NPU **禁止**：宣称「真机/满核交付已齐」；打对外 `#交付#` 完结话术前须 NPU 绿或用户明示豁免。

## 明确不做 / 缓做

- 默认全量重跑 SIM Sign 当晋级硬门禁。  
- N=40 正确性对拍（吞吐另册）。  
- 改 87 常量冒充 44/65。  
- **擅自** git 分叉 / commit / push。

## 复制清单（执行时）

详见晋级计划 §3–§4。摘要：

```text
exp-fips204-mldsa-{keygen,sign,verify}-aiv-ntt-{44,65}/
  → stable-fips204-mldsa-{keygen,sign,verify}-aiv-ntt-{44,65}/
须含：pkLocal/skLocal/WriteOk+kOkStride；customspec 改名前缀；INDEX；写出审计表勾完再测。
```
