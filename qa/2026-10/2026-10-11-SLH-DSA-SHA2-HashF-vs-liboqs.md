# 2026-10-11 — SLH-DSA-SHA2 HashF Bridge · vs liboqs

关键字：**liboqs `prm->h_f`** · 六参数 · batch=1/35 · CPU+SIM+NPU · **36/36 PASS**

## 对拍口径

| 层 | 内容 |
|----|------|
| 权威 golden | liboqs `thirdparty/liboqs/.../slh_sha2.c` → `sha2_256_f`（`prm->h_f`） |
| Host 辅证 | `hashlib.sha256`：`Trunc_n(SHA-256(PK.seed ‖ 0*(64−n) ‖ ADRSc ‖ M1))` |
| 设备 | 嵌入 `kGoldenY`（= liboqs）自检 → `device_pass=1` |
| 验收脚本 | `gen_data.py` 强制 `hashlib == liboqs`；`verify_result.py` 再验三方一致 |

形参布局：`x = PK.seed[n] ‖ ADRS[32] ‖ M1[n]`（设备内压 ADRSc）。  
Host 工具：`ascendc-tests/probe-f205-slhdsa-sha2-hash-batch/host_liboqs_hashf.c`

## 结果

| 环境 | 行数 | 结果 |
|------|-----:|------|
| CPU | 12（6×{1,35}） | **PASS** · `hashlib==liboqs` + `vs=liboqs+hashlib` |
| SIM | 12 | **PASS**（嵌入 golden = liboqs） |
| NPU | 12 | **PASS**（HiDevLab 910B4） |

合计 **36/36**。

### TSV

- CPU+SIM：[`artifacts-sha2-hash-batch-liboqs-summary.tsv`](artifacts-sha2-hash-batch-liboqs-summary.tsv)  
- NPU：[`artifacts-sha2-hash-batch-liboqs-npu-summary.tsv`](artifacts-sha2-hash-batch-liboqs-npu-summary.tsv)  
- 远端 NPU stamp：`/workspace/user_data/sha2_hash_batch_liboqs_npu_*`（见 `sha2_hash_batch_liboqs_npu.latest`）

### 复现

```bash
# CPU + SIM
INCLUDE_SIM=1 bash ascendc-tests/probe-f205-slhdsa-sha2-hash-batch/scripts/run_six_param_liboqs_matrix.sh

# 单行
cd ascendc-tests/probe-f205-slhdsa-sha2-hash-batch
SLH_PARAM=128f SLH_BATCH=35 bash run.sh -r cpu -v Ascend910B4
```

## 与端到端探针关系

`probe-f205-slhdsa-sha2-device` 的 KeyGen/WOTS/Sign/Verify 早已 vs liboqs（见六参数用例矩阵）。  
本探针把 **HashF 砖**单独钉到 liboqs `h_f`，补齐 Bridge 微基准的权威对照。

## 未 commit / 未 push
