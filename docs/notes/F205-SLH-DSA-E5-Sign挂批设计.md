# E5 Sign 挂批设计（`C-SLHDSA-SIGN-VEC-SIM`）

## 已完成

### E5a 预备砖（hash-batch）

`SLH_PROBE=sign_dispatch`：同核 WOTS leaf0 批 + FORS 叶子批。SIM tick **3770669**。

### E5b device ForsSign PRF 批

`SLH_FORS_PRF_BATCH`：k 路 FORS_PRF → `ProcessInline`；auth `ForsNode` 标量。  
CPU sign 128f/128s vs liboqs **PASS**。

### E5c device WOTS PK 同一步批

`SLH_WOTS_PK_BATCH`：`XmssNode` / `WotsPkgenLeaf0` 用 1×PRF(35)+15×F(35)。  
CPU keygen/sign/wots/verify **PASS**。  
**SIM 性能：默认关闭。** 干净对照标量 OneShot **2995101** 最快；ProcessInline 批反而 +11%～23%。  
**NPU（n=16）**：`SLH_WOTS_PK_BATCH` 默认开（2026-10-20 Sign-128f stable −11.5% / incubating −15%）。  
详见 [`qa/2026-10/2026-10-09-SLH-DSA-WOTS批变慢根因.md`](../qa/2026-10/2026-10-09-SLH-DSA-WOTS批变慢根因.md)。

## 仍待（关闭 SIGN-VEC）

1. 全量 **Sign SIM** accept vs liboqs + tick 对照（粗估数十小时）
2. 可选：`WotsSign` 变长 chain 的逐步批；FORS 同层 `ShakeH` 批
3. Methodology Reviewer

## 开关

```bash
SLH_FORS_PRF_BATCH=1 SLH_WOTS_PK_BATCH=1 \
  SLH_PARAM=128f SLH_MODE=sign bash run.sh -r cpu -v Ascend910B4
# =0 回退标量
```
