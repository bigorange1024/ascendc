# FIPS 203 ML-KEM-512 Alg.14 K-PKE.Encrypt — baseline-registry（骨架）

**主题**：Alg.14 Encrypt（k=2）交付/预研侧 golden / KAT 计算块登记  
**适用（目标）**：`examples/frozen/frozen-exp-mlkem-512-incubating/exp-fips203-mlkem-pke-encrypt-k2/`  
**参数卡**：[fips203-mlkem512-parameter-card.md](fips203-mlkem512-parameter-card.md)  
**状态**：**Ops12 交付登记（2026-09-18）**（2026-07-27）；incubating 绿后补登记

**现行交付（2026-09-18 Ops12 双路线）**：`examples/stable/ml-kem/ml-kem-512/cube-ntt/stable-fips203-mlkem-pke-encrypt-cube-ntt-k2` · `examples/stable/ml-kem/ml-kem-512/aiv-ntt/stable-fips203-mlkem-pke-encrypt-aiv-ntt-k2`；预研源 `examples/incubating/ml-kem/ml-kem-512/`。
**SIM 证据**：`qa/artifacts/ops12-derive-512-768/sim/`（incubating）· `qa/artifacts/stable-ops12-512-768-sim/`（stable 复验）。


---

## 1. 生产 I/O（黑盒）

| 角色 | 尺寸 | 说明 |
|------|------|------|
| 输入 `ek_pke`/`m`/coins | 800+32+… | 见参数卡 |
| 输出 `c` | **768 B** | c1‖c2 |

中间量默认 **禁止**落盘（调试 dump 标非默认）。

---

## 2. 计算块登记

| 计算块 | 用途 | 已验证来源 | 状态 |
|--------|------|------------|------|
| liboqs `ML-KEM-512` oracle | KAT / 交叉 | `OQS_KEM_ml_kem_512_*`；`MLKEM_PARAM=512` fixture | **待登记**（glue 必达） |
| CBD η=2 / Compress 10·4 | Encrypt 噪声与压缩 | 待 B1/B3a 获证后登记 | 待补 |

---

## 3. 明确禁止

- 用 ML-KEM-768/1024 fixture 改长度冒充 512。
- 在 golden 路径重写未登记的 NTT/CBD/ByteEncode/Compress 核心。
- 缺项时继续写基准计算（须停下补本表）。

---

## 4. 维护

P0 仅骨架；各波次补缺后在本表追加命令、fixture 与提交。
