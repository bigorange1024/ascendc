# ML-DSA incubating → stable 晋级门禁（aiv-ntt · 44/65/87）

**口径**：与 KEM 办公室回归同精神——**先 liboqs 同 I/O 闭环，再谈 `#交付#`**。  
**SIM**：Sign CAModel 单次可达数十分钟；**不作默认门禁**，但本轮 Cloud 已手工抬预算跑通，可作旁证。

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
| 工件 | `/opt/cursor/artifacts/mldsa_liboqs_rt_sim/`（overnight / phase_b2 / phase_87_mi2） |

写出类教训：[`docs/notes/AscendC-MULTI_INST-标量GM写丢32B-知识库.md`](../notes/AscendC-MULTI_INST-标量GM写丢32B-知识库.md) · `D-HOST-GM-LOCAL-DATACOPY`。

入口：

```bash
MLDSA_PARAMS="87 65 44" CPU_TRIALS=3 SIM_TRIALS=0 \
  bash scripts/incubating_mldsa_liboqs_roundtrip.sh
MULTI_INST=2 MLDSA_PARAMS="87 65 44" CPU_TRIALS=1 SIM_TRIALS=0 \
  bash scripts/incubating_mldsa_liboqs_roundtrip.sh
# 旁证（慢）：SIM_TRIALS=1 SIGN_SIM_BUDGET_SEC=14400 …
```

## 待齐（真机）

| 项 | 入口 | 状态 |
|----|------|------|
| **NPU × liboqs RT** | `MLDSA_PARAMS="87 65 44" NPU_TRIALS=1 bash scripts/cannlab/run_mldsa_liboqs_rt_from_agent.sh` | **阻塞：国庆无卡** |

NPU 绿后才复制 `exp-*` → `examples/stable/.../stable-*` 并打 `#交付#`（**44/65 尚无 stable**；87 已有 stable，须与 incubating 写出面同步）。

## stable-87 维护（无 NPU 也可做）

- KeyGen：`pkLocal`+`skLocal`+`CopyWordsToGm`（与 incubating 同族）  
- Verify：`WriteOk` DataCopy + `kOkStrideBytes=32` + Host pack  
- Sign：无额外 Host 可见标量 GM 字节写面（本轮未改）

## 明确不做 / 缓做

- **默认**把 SIM RT 当晋级硬门禁（成本高）；旁证已采则可引用。  
- **N=40 正确性对拍**：吞吐已用；正确性以 N=1 + 小 N（2）+ 随机 trial 为主。  
- **改业务核冒充对拍**：禁。  
- 无 NPU 时 **不**新建 44/65 `stable-*` 目录冒充交付。

## 无 NPU 时仍可做

1. ~~补 44/65 baseline-registry~~：**已做**  
2. 刷新 STATUS / 本门禁（SIM 旁证 + stable-87 写出回灌）  
3. ~~CPU 加压~~：**不做**  
4. 预写 44/65 晋级复制清单（见下），**不执行** `#交付#`  
5. qa / AGENTS 入口同步  

### 44/65 晋级复制清单（NPU 绿后执行）

```text
examples/incubating/ml-dsa/ml-dsa-{44,65}/aiv-ntt/exp-fips204-mldsa-{keygen,sign,verify}-aiv-ntt-{44,65}/
  → examples/stable/ml-dsa/ml-dsa-{44,65}/aiv-ntt/stable-fips204-mldsa-{keygen,sign,verify}-aiv-ntt-{44,65}/
须含：pkLocal/skLocal/WriteOk+kOkStride；改名 customspec；登记 INDEX；再 #交付#
```
