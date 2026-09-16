# ⛔ 已冻结（2026-09-16）— ML-KEM-1024 incubating Encrypt/Decrypt/Encaps/Decaps

**原路径**：`examples/incubating/ml-kem/ml-kem-1024/exp-fips203-mlkem-{pke-encrypt,pke-decrypt,kem-encaps,kem-decaps,kem-decaps-ct}-k4/`  
**冻结类型**：**不可再用**（与同代 stable 同源；NPU 卡死根因未找到）

## 包内目录

| 目录 | Alg |
|------|-----|
| `exp-fips203-mlkem-pke-encrypt-k4/` | 14 Encrypt |
| `exp-fips203-mlkem-pke-decrypt-k4/` | 15 Decrypt |
| `exp-fips203-mlkem-kem-encaps-k4/` | 20 Encaps |
| `exp-fips203-mlkem-kem-decaps-k4/` | 21 Decaps |
| `exp-fips203-mlkem-kem-decaps-ct-k4/` | 21 Decaps CT |

## 冻结原因

与 [`../frozen-stable-mlkem-1024-enc-decaps/FROZEN.md`](../frozen-stable-mlkem-1024-enc-decaps/FROZEN.md) **同判**：卡死根因未找到 → 本路线不可用。  
KeyGen incubating 副本进 [`../../history/`](../../history/INDEX.md)，不在本包。

## 禁令

- **禁止**作活跃入口或实现模板。  
- **允许**：只读判决书与历史记录。

## 继任（examples 外）

[`graph-tests/`](../../../graph-tests/INDEX.md) Ops12 FIXED 十二算子。
