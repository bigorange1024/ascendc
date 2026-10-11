# probe-f205-sha2-toy

AscendC SHA-256 / SHA-512 标量基线与优化矩阵探针（对照 `docs/notes/F205-SHA2-AscendC优化实验图谱.md`）。

## 模式

| SHA2_MODE | 含义 | 默认用例 |
|-----------|------|----------|
| s0 | 标量 OneShot 基线 | short_abc |
| s1 | state_seeded | seed_rest |
| s3 | 轮函数 ×4 展开 | short_abc |
| s4 | BE 字宽装载 | short_abc |
| b0 | N×标量批标尺 | batch35_short |
| mb4 / mb8 | multi-buffer L=4/8 | batch35_short |
| pi | UB 批壳负对照 | batch35_short |
| aiv | 多 AIV 分片 | batch35_short |
| h512 | SHA-512 标量 | sha512_abc |

## 跑法

```bash
SHA2_MODE=s0 bash run.sh -r cpu -v Ascend910B4
SHA2_MODE=s0 bash run.sh -r sim -v Ascend910B4
bash scripts/run_sha2_opt_matrix.sh
```
