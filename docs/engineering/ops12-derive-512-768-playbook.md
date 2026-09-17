# ML-KEM-512/768 Ops12 派生 — 共享参数与分工（2026-09-17）

**目标**：`examples/incubating/ml-kem/ml-kem-{512,768}/{cube-ntt,aiv-ntt}/` 共 **24** 个 `exp-*`。  
**模板**：`examples/incubating/ml-kem/ml-kem-1024/{cube-ntt,aiv-ntt}/exp-*-k4/`（结构/launch/NTT 路线）。  
**参数对照**：FIPS 203 + 只读参考 `examples/frozen/frozen-exp-mlkem-{512,768}-incubating/`（尺寸/η；**勿**把 frozen 当上机默认或整树解冻）。  
**禁令**：勿改 `ml-kem-1024/`；勿写 `examples/stable/`；勿并行 SIM（主控顺序测）。

## FIPS 参数速查

| 组 | k | η1 | η2 | du | dv | ek_pke | dk_pke | ek_kem | dk_kem | c |
|----|---|----|----|----|----|--------|--------|--------|--------|---|
| 512 | 2 | 3 | 2 | 10 | 4 | 800 | 768 | 800 | 1632 | 768 |
| 768 | 3 | 2 | 2 | 10 | 4 | 1184 | 1152 | 1184 | 2400 | 1088 |
| 1024 | 4 | 2 | 2 | 11 | 5 | 1568 | 1536 | 1568 | 3168 | 1568 |

（字节以 FIPS 203 / liboqs 为准；实现内以 gen_data + golden 自洽。）

## 目录命名

```text
examples/incubating/ml-kem/ml-kem-512/
  cube-ntt/exp-fips203-mlkem-{pke-keygen,pke-encrypt,pke-decrypt,kem-keygen,kem-encaps,kem-decaps}-cube-ntt-k2/
  aiv-ntt/exp-fips203-mlkem-{…}-aiv-ntt-k2/
examples/incubating/ml-kem/ml-kem-768/
  cube-ntt/…-cube-ntt-k3/
  aiv-ntt/…-aiv-ntt-k3/
```

每用例须有 **history-PKE 深度** `*-实现方案-customspec.tex`（约 280+ 行；生成器：
`scripts/gen_incubating_ops12_customspecs.py`，覆盖 1024/512/768）。简骨架（~76 行）**不算**终态。

## 四路并行分工（互不重叠）

| Agent | 负责根目录 | 源模板 |
|-------|------------|--------|
| A | `…/ml-kem-512/cube-ntt/` ×6 | `…/ml-kem-1024/cube-ntt/*-k4` |
| B | `…/ml-kem-512/aiv-ntt/` ×6 | `…/ml-kem-1024/aiv-ntt/*-k4` |
| C | `…/ml-kem-768/cube-ntt/` ×6 | `…/ml-kem-1024/cube-ntt/*-k4` |
| D | `…/ml-kem-768/aiv-ntt/` ×6 | `…/ml-kem-1024/aiv-ntt/*-k4` |

## 派生检查清单（每算子）

1. rsync/cp 对应 1024 用例 → 新名（k4→k2/k3；1024→512/768）  
2. 改 customspec 标题/参数/I/O 字节  
3. 全局替换：`kK`/`K`/`kKyberK`、目录名、STATUS、run.sh 注释  
4. Â 矩阵：k² 个 SampleNTT（4 / 9 / 16）；布局头勿留 a_hat16 当 k≠4  
5. CBD η1：512 必须 η1=3；768/1024 η1=2  
6. Compress du/dv 按上表  
7. gen_data / golden / liboqs `--param 512|768`  
8. 中文注释文件头更新参数组  
9. **本 agent 不做** `run.sh -r sim`（主控顺序测）

## 完成后回报主控

- 已建路径列表（6）  
- 已知未改完的硬编码点  
- 未跑测试（预期）
