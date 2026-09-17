# STATUS — exp-fips203-mlkem-pke-decrypt-cube-ntt-k2

| 项 | 内容 |
|----|------|
| **customspec** | [`exp-fips203-mlkem-pke-decrypt-cube-ntt-k2-实现方案-customspec.tex`](exp-fips203-mlkem-pke-decrypt-cube-ntt-k2-实现方案-customspec.tex)（PDF 同轮编译） |
| **路线** | cube-ntt · Ops12 派生自 1024 `*-cube-ntt-k4` |
| **自包含** | 本目录完整副本；禁 graph-tests/ascendc-tests/thirdparty 编译依赖；仅 `library/shared` + CANN 壳 |
| **参数组** | ML-KEM-512（k=2, η1=3, η2=2, du=10, dv=4） |
| **I/O 字节** | ek=800 · dk_pke=768 · dk_kem=1632 · c=768 |


## 派生状态（2026-09-17 Agent A）

由 `ml-kem-1024/cube-ntt/*-k4` 复制改写为 ML-KEM-512（k=2）。**未跑** CPU/SIM（主控测）。

### 已知 HOTSPOT（未完全闭环）

1. **KeyGen CBD η1=3**：vendor 仍为 `pass-test-f203-alg8-cbd-eta2-k4`（η=2、PRF=128）；须换 η=3（192B）并校对 AIV 行表 / `ROWS=4`。
2. **vendor 目录名仍带 `-k4`**：`a_hat16_*` 文件名保留；`kKyberK=2` 已改，Â 计数 =4。
3. **PKE liboqs 交叉**：无 `liboqs_pke_ref` 512；Encrypt/Decrypt golden 暂 Host 自洽 / kem 切片。
4. **CBD P2 行表 / ROWS_PER_AIV**：从 k=4 双 AIV 表改写后需 SIM 验证。
5. **NTT_BENCH 默认=2**（=k）；与 1024 的 4 不同。


```bash
bash run.sh -r cpu -v Ascend910B4
SIM_DIRECT=1 bash run.sh -r sim -v Ascend910B4
```
