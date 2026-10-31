# 2026-10-31 · FIPS203 ML-KEM KeyGen · SampleNTT 多核单用例分片 · SIM

关键字：**KEM_KEYGEN_A_SHARD** · SampleNTT · \(k^2\) · **1.20–1.59×** · T-f203-204-reuse-f205

## 结论（多核单用例 · KeyGen）

| 判断 | 内容 |
|------|------|
| **值得做吗** | **值得试**：\(k^2\) 路 SampleNTT 独立，可 Host Prep→AShard→Body |
| **SIM 收益** | 中等：**512@4 → 1.20×**；**768@9 → 1.40×**；**1024@16 → 1.59×** |
| **为何不到核数倍** | CBD / NTT / matvec / 编码仍在 Body 串行；分片只砍 Â |
| **正确性** | CPU liboqs 对拍：三参数 base + 最优档 **全 PASS** |
| **相对 F204 KeyGen** | DSA POLY+PREP@16 达 2.57–4.24×；KEM 仅 Â 分片，量级更接近 DSA Sign Â-shard |

**一句话**：ML-KEM KeyGen **多核单用例可行、SIM 有正收益但中等**；优先 1024；CBD 叠片 SIM 无净收益；Encaps Â 已落地（CPU 绿；SIM 弱收益/环境回归待恢复）；NPU/T_io 未采。

## 用例（新建 3 棵）

| 参数 | \(k^2\) | 树 |
|------|--------:|----|
| 512 | 4 | [`exp-…-k2-a-shard`](../../examples/incubating/ml-kem/ml-kem-512/aiv-ntt/exp-fips203-mlkem-kem-keygen-aiv-ntt-k2-a-shard/) |
| 768 | 9 | [`exp-…-k3-a-shard`](../../examples/incubating/ml-kem/ml-kem-768/aiv-ntt/exp-fips203-mlkem-kem-keygen-aiv-ntt-k3-a-shard/) |
| 1024 | 16 | [`exp-…-k4-a-shard`](../../examples/incubating/ml-kem/ml-kem-1024/aiv-ntt/exp-fips203-mlkem-kem-keygen-aiv-ntt-k4-a-shard/) |

开关：`KEM_KEYGEN_A_SHARD=1`；`MULTI_INST=N` = 分片核数（单槽）。  
相位：Prep(1) → AShard(N) → Body(1)；禁 SyncAll。

## SIM Total tick（Σ 各 launch）

| 参数 | 基线 N=1 | 分片 | tick | 倍率 |
|------|--------:|------|-----:|-----:|
| 512 | **468829** | A@4 | **389585** | **1.20×** |
| 768 | **824256** | A@9 | **588518** | **1.40×** |
| 1024 | **1364218** | A@4 | 967040 | 1.41× |
| 1024 | 同上 | A@8 | 892890 | 1.53× |
| 1024 | 同上 | A@16 | **859894** | **1.59×** |

TSV：[`artifacts/mlkem-kg-sim-all.tsv`](artifacts/mlkem-kg-sim-all.tsv) · `/opt/cursor/artifacts/mlkem-kg-sim-all.tsv`

## 命令

```bash
cd examples/incubating/ml-kem/ml-kem-1024/aiv-ntt/exp-fips203-mlkem-kem-keygen-aiv-ntt-k4-a-shard
KEM_KEYGEN_A_SHARD=1 MULTI_INST=16 bash run.sh -r sim -v Ascend910B4
```

## 续：KeyGen CBD 叠片（`KEM_KEYGEN_CBD_SHARD`）

相位：Prep → AShard → **CbdShard(N)** → Body（Body 见 `meta[96]==0xCB` 跳过 CBD）。

| 参数 | A-only tick | A+CBD tick | 相对 A-only |
|------|------------:|-----------:|------------:|
| 512@4 | 389585 | **406344** | **更慢**（+4.3%） |
| 768@9 | 588518 | **593306** | 近持平（+0.8%） |
| 1024@16 | 859894 | **865850** | 近持平（+0.7%） |

**结论**：**不建议默认开 CBD 分片**——多一次 launch/sync，CBD 工作量小（\(2k\) poly），SIM 无净收益。TSV：[`artifacts/mlkem-kg-acbd-sim.tsv`](../artifacts/mlkem-kg-acbd-sim.tsv)。

## 续：Encaps SampleNTT 分片（`KEM_ENCAPS_A_SHARD`）

| 参数 | \(k^2\) | 树 |
|------|--------:|----|
| 512 | 4 | [`exp-…-encaps-…-k2-a-shard`](../../examples/incubating/ml-kem/ml-kem-512/aiv-ntt/exp-fips203-mlkem-kem-encaps-aiv-ntt-k2-a-shard/) |
| 768 | 9 | [`exp-…-encaps-…-k3-a-shard`](../../examples/incubating/ml-kem/ml-kem-768/aiv-ntt/exp-fips203-mlkem-kem-encaps-aiv-ntt-k3-a-shard/) |
| 1024 | 16 | [`exp-…-encaps-…-k4-a-shard`](../../examples/incubating/ml-kem/ml-kem-1024/aiv-ntt/exp-fips203-mlkem-kem-encaps-aiv-ntt-k4-a-shard/) |

相位：Prep（ek→ρ meta，轻量）→ AShard(N) → Body（FO+CBD+Decode+Encrypt；Â 已在 GM）。禁 SyncAll。

| 验证 | 结果 |
|------|------|
| CPU liboqs | 三参数 base + 最优档 **全 PASS** |
| SIM（本会话曾绿） | 512 base **816598** / ash4 **735546** → **~1.11×** |
| SIM（会话后段） | **stable Encaps 亦 FAIL**（K/c 错，同错误模式）；环境侧回归，**非 a-shard 独有**。768/1024 Encaps SIM 矩阵未收口 |

TSV（暂存）：[`artifacts/mlkem-enc-sim.tsv`](../artifacts/mlkem-enc-sim.tsv)。

**一句话（Encaps）**：多核单用例 **CPU 正确、SIM 曾见弱正收益（~1.1×）**；Encaps SIM 环境需先恢复（对照 stable）再扩矩阵；NPU 后置。

## 未做

- Encaps SIM 全矩阵收口（blocked：stable Encaps SIM 环境回归）  
- Decaps Â 分片；行 matvec 分片  
- NPU T_io  
- cube-ntt 路线
