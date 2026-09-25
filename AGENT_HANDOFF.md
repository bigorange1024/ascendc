# AGENT_HANDOFF

**日期**：2026-09-25  
**分支**：`cursor/freeze-agent-mldsa-ntt-author-only`

---

## ★ 实机结果（910B3 · 今日）

### ① ML-DSA-87 KeyGen（正确性已绿 + lean ΣTD）

| mem | 正确性 | Σ Task Duration |
|-----|--------|-----------------|
| ub | PASS | **2926.6 µs** |
| gm | PASS | **2287.2 µs** |

证据：`/mnt/workspace/dsa87_keygen_ub_gm_ab_20260925T112340Z`（正确性轮 `…T111449Z`）

### ② ML-KEM-1024 满核（正确性已绿 + lean ΣTD / 吞吐）

| route | N | ΣTD µs | η vs N1 | ops/s |
|-------|---|--------|---------|-------|
| aiv | 1 | 840.7 | 1.00 | 1189 |
| aiv | 2 | 842.5 | 0.998 | 2374 |
| aiv | 40 | 852.4 | 0.986 | **46926** |
| cube | 1 | 675.6 | 1.00 | 1480 |
| cube | 2 | 679.6 | 0.994 | 2943 |
| cube | 20 | 706.8 | 0.956 | **28295** |

证据：`/mnt/workspace/kem1024_fullchip_20260925T113511Z`  
收工：**未挂 keepalive**；用户已关机（2026-09-25）

---

## ★ 入口

| 项 | 路径 |
|----|------|
| 一键 | `scripts/cannlab/sync_then_run_from_agent.sh`（默认 dsa-then-kem） |
| CANNLab 铁律 | 禁 pull · ①DSA→②KEM满核 · 测完禁 keepalive |
