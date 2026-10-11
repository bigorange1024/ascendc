# AscendC SHA2 优化实验图谱

**状态**：**NPU 已盖章**（2026-10-10）  
**详设来源**：图谱推理（hypothesis→experiment→evidence）  
**算法调研**：[`F205-SHA2算法调研与AscendC实现路径.md`](F205-SHA2算法调研与AscendC实现路径.md)  
**SIM 证据**：[`qa/2026-10/2026-10-10-SHA2-AscendC优化矩阵.md`](../../qa/2026-10/2026-10-10-SHA2-AscendC优化矩阵.md)  
**NPU 证据**：[`qa/2026-10/2026-10-10-SHA2-NPU单核lean矩阵.md`](../../qa/2026-10/2026-10-10-SHA2-NPU单核lean矩阵.md)

## 工作负载

| 档 | 形参 | N |
|----|------|--:|
| W1 | 单条短消息 | 1 |
| W2 | 独立同形短消息批 | **35**（MB 公平用 32） |

## 节点与最终判决（以 NPU ΣTD 为准）

| ID | 技术 | NPU ΣTD | 判决 |
|----|------|---------|------|
| S0 | 标量 OneShot | 6.961 µs（short_abc） | **标尺 / 默认** |
| S1 | state_seeded | 9.900 vs S0 10.040（−1.4%） | **保留接口**（微赚） |
| S3 | 轮×4 | +0.3% | **kill** |
| S4 | BE 开关 | −2.6% | **中性 / 不开** |
| B0 | 单核 N×标量 | 112.1 µs（batch35） | **批默认** |
| M4/M8 | multi-buffer | +19% / +25% vs B0@32 | **kill** |
| PI | UB 批壳 | +37% vs B0@35 | **kill** |
| AIV | 多核分片 | — | **不做**（产品） |
| H512 | SHA-512 标量 | 7.760 µs | **可用** |

## 锁定默认

- 单流 / 批：**标量**；批 = **1 AIV × N×OneShot**  
- 保留：`state_seeded` API  
- 禁：MB、UB 批壳、多核分片作默认  
- 工程：大端 I/O `volatile` 逐字节（避 ccec `bswap`）
