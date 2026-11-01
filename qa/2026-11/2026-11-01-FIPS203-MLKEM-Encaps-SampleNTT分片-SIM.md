# 2026-11-01 · FIPS203 ML-KEM Encaps · SampleNTT 多核单用例分片 · SIM 收口

关键字：**KEM_ENCAPS_A_SHARD** · SampleNTT · SHA3 对齐 · **1.12–1.34×** · T-f203-204-reuse-f205

## 根因（先修再采）

Encaps SIM（含 **未改 stable**）曾稳定错 `K/c`。根因：`fips203_device_sha3.hpp` R4 对栈上 `in[]`/`md[]` 做 **未对齐 `u64` reinterpret 宽读/写**；Encaps `H(ek)`（800B SHA3-256）必现，KeyGen 短消息易「看起来绿」。

**修复**：`XorBytes` / `XorFullRateLanes` / SHA3-512 写出改回 `LoadPartialLane` / 字节写。stable Encaps SIM 复验 **PASS**（tick≈813966）。

## Encaps Â-shard SIM（Σ Total tick）

| 参数 | 基线 N=1 | 分片 | tick | 倍率 |
|------|--------:|------|-----:|-----:|
| 512 | **825965** | A@4 | **736868** | **1.12×** |
| 768 | **1329464** | A@9 | **1072183** | **1.24×** |
| 1024 | **1983775** | A@4 | 1581377 | 1.25× |
| 1024 | 同上 | A@8 | 1509346 | 1.31× |
| 1024 | 同上 | A@16 | **1477716** | **1.34×** |

CPU：三参数 base + 最优档 liboqs **全 PASS**（昨已采）。KeyGen A_SHARD SIM 抽检仍绿。

TSV：`/opt/cursor/artifacts/mlkem-enc-sim.tsv`

## 结论

| 判断 | 内容 |
|------|------|
| Encaps 多核单用例 | **可行**；SIM 弱–中等正收益，弱于 KeyGen Â（1.20–1.59×） |
| 为何更弱 | Body 含 FO+CBD+NTT/matvec/pack；分片只砍 Â |
| SHA3 | **必须**字节安全吸收/写出；勿对栈缓冲 u64 宽访问 |

## 未做

- NPU T_io  
- cube-ntt  

（Decaps Â 见同日 [`…Decaps…`](2026-11-01-FIPS203-MLKEM-Decaps-SampleNTT分片-SIM.md)。）
