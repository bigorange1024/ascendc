# 2026-09-30 — ML-DSA-87 incubating aiv-ntt 初版（规格 + 原型 + MULTI_INST）

关键字：**ML-DSA-87** · **aiv-ntt** · **customspec** · **MULTI_INST** · incubating · CPU PASS

## 结论

1. 三份详细 customspec（~450–507 行 + PDF）对齐 history KEM 深度，落在  
   `examples/incubating/ml-dsa/ml-dsa-87/aiv-ntt/exp-fips204-mldsa-{keygen,sign,verify}-aiv-ntt-87/`。
2. 自探针 vendor 落地初版实现；**day-1** 注入 `MULTI_INST`（entry `GetBlockIdx` 步进 + Host env）；业务核不因 N 改写。
3. CPU 验收：KeyGen mi=1/2；Sign mi=1；Verify accept+reject 与 mi=2 accept。

## 命令（N 核仅改 env）

```bash
MULTI_INST=N bash run.sh -r cpu -v Ascend910B4   # 在各 exp 目录
```

## 产物

- customspec `.tex`/`.pdf` ×3
- 日志：`/opt/cursor/artifacts/mldsa87-*-cpu-*.log` · KeyGen SIM `mldsa87-keygen-sim-mi1.log`
- 未 commit/push（等用户指令）

## 用户拍板（同日续）

- SIM：examples ml-dsa-87 **三算子各单次**；可分三次串行，禁一次并行跑完。
- SIM 齐 → **下午写 stable**；实机 **incubating+stable 一并测**。
- KeyGen SIM 已 PASS；下刀串行 Sign SIM → Verify SIM。

---

## 续：stable 晋级（同日 · 用户「先推送再写 stable」）

1. incubating 已推 `757c4401`。
2. `#交付#`：baseline-registry 定稿 → 复制三算子至  
   `examples/stable/ml-dsa/ml-dsa-87/aiv-ntt/stable-fips204-mldsa-{keygen,sign,verify}-aiv-ntt-87/`。
3. **单核/满核接口锁定**：`MULTI_INST=1` / `--aiv 1`；满核 `MULTI_INST≤40` / `--aiv N`；`blockDim=N`，每 AIV 一份完整用例。
4. stable CPU：**PASS** ×3 · `MULTI_INST=1` 与 `MULTI_INST=2`（Ascend910B4）。
5. 上机待测：单核 + 满核各跑单用例（incubating+stable）。
6. **不补** stable SIM（用户：中午未明说、现无时间补测）；云侧以 CPU 冒烟 + incubating SIM 为据，直接上 NPU。
7. NPU 配方就绪：`scripts/cannlab/dsa87_stable_incubating_multi_inst_npu.sh`；一键 `sync_then_run_from_agent.sh dsa-mi`。

## NPU 实跑（同日 · 开机后）

- tip `3edc1dad` bundle 齐；`dsa-mi` 交测完成（OUT=`dsa87_mi_npu_20260930T064002Z`）。
- **单核 mi=1**：incubating+stable ×3 **6/6 PASS**；lean ΣTD KeyGen≈2150µs Sign≈3120µs Verify≈2418µs。
- **满核 mi=40**：Sign+Verify **4/4 PASS**；**KeyGen 双树 FAIL**（核 rc=0，pk 多实例错）。
- 二分：KeyGen `MULTI_INST≥2` 即挂（N=2 仅 `inst1`）；CPU 孪生 mi=2 曾绿 → NPU 多 AIV KeyGen 缺陷，非「满核容量」 alone。
- 未挂 keepalive。

## 续：KeyGen 多 AIV 修复 + 性能回写（同日）

1. 根因：失败核 `pk` 恰好丢 **1×32B**（多为 ρ 全 0），`sk` 仍对 → 标量 `__gm__ uint8` 写 pk 不可靠。
2. 修复 tip `902e3908`：`pkLocal` + `CopyWordsToGm`（UB→GM MTE3）。KeyGen mi=1/2/40 ×双树 **PASS**。
3. lean 全量（KeyGen + Sign/Verify · mi=1/40 ×双树）已写入 [`active_metrics_summary.md`](../active_metrics_summary.md) **B3a**；Sign/Verify lean stamp `dsa87_sv_lean_20260930T082745Z`。
4. 机时：采齐后说 **不用了**（无 keepalive）。

