# AGENT_HANDOFF

**日期**：2026-10-20  
**分支**：`main`  
**机时**：**不用了**

## ★ 本轮结论 · FIPS205 暂收口

主人确认：**FIPS 205 暂时做到这个程度**。单用例（V2 多核分片）相对本树 NPU 单核已有明确延迟收益，可告一段落。

### 已交付（stable）

| 项 | 状态 |
|----|------|
| V1 吞吐 | `MULTI_INST×BATCH` · 表 A/B 已在 `qa/pqc_operators_perf.md` §7/§8 |
| V2 单用例延迟 | 同树 dual-flag `SLH_*_SHARD` · SHAKE+SHA2 × 6 参数 × KG/Sign/Ver · NPU 36/36 |
| vs ON | KeyGen ≈ −93%~−95%；Sign ≈ −61%~−87%；Verify ≈ −72%~−84% |
| vs liboqs 单线程 C ref | 粗对比已记：KeyGen 常胜；Sign/Verify 多 param 上 CPU 持平/更快（跨平台） |

- 矩阵：`qa/2026-10/2026-10-20-stable-{SHAKE,SHA2}-多核单用例-全矩阵-NPU.md`
- liboqs：`qa/2026-10/2026-10-20-liboqs单线程ref-vs-NPU-V2.md`
- 主表表 C：**指针**（未强制内嵌全表）

### 明确不做 / 后置

- 不再扩 FIPS205 机时做下一轮 Sign/Verify 追 CPU / 减 launch 大改
- 表 C 全表内嵌 `pqc_operators_perf.md`：可选，非阻塞
- SyncAll 设备内屏障：仍禁；现状 Host 多 launch 可接受

## ★ 下一刀

**FIPS205 暂停。** 新任务等主人点名（可转 203/204 或其他）。

## ★ 机时纪律

首句「要用 / 不用了」。测完禁 keepalive。
