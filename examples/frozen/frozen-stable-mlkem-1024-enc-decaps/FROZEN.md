# ⛔ 已冻结（2026-09-16）— ML-KEM-1024 stable Encrypt/Decrypt/Encaps/Decaps

**原路径**：`examples/stable/ml-kem/ml-kem-1024/stable-fips203-mlkem-{pke-encrypt,pke-decrypt,kem-encaps,kem-decaps,kem-decaps-ct}-k4/`  
**冻结类型**：**不可再用**（NPU Encaps/Decaps/相关加解密 **卡死根因未找到**；只能认为本路线不可用）

## 包内目录

| 目录 | Alg |
|------|-----|
| `stable-fips203-mlkem-pke-encrypt-k4/` | 14 Encrypt |
| `stable-fips203-mlkem-pke-decrypt-k4/` | 15 Decrypt |
| `stable-fips203-mlkem-kem-encaps-k4/` | 20 Encaps |
| `stable-fips203-mlkem-kem-decaps-k4/` | 21 Decaps |
| `stable-fips203-mlkem-kem-decaps-ct-k4/` | 21 Decaps CT |

## 冻结原因

| 类别 | 说明 |
|------|------|
| **NPU 卡死** | Encaps/Decaps（及相关加解密路径）存在运行时卡死；**根因始终未定位** |
| **用户判决** | 在根因缺失前提下，只能认为 **本 examples stable 路线不能使用** |
| **与 KeyGen 区分** | 同代 PKE/KEM KeyGen **无**已知卡死 → 进 [`../../history/`](../../history/INDEX.md)，**不**进本包 |

## 禁令

- **禁止**编译跑测作交付 / 上机入口。  
- **禁止**抄核/Host 编排进活跃 `exp-*` / 新 `stable-*` / graph-tests FIXED。  
- **允许**：只读本 `FROZEN.md` 与历史 STATUS/customspec。

## 继任（examples 外）

[`graph-tests/enc_cann_ntt/`](../../../graph-tests/enc_cann_ntt/) · [`dec_cann_ntt/`](../../../graph-tests/dec_cann_ntt/) · [`aiv-kem-vector-sim/`](../../../graph-tests/aiv-kem-vector-sim/)（Ops12 FIXED；**非**本 frozen 源码续作）

同代 incubating 副本：[`../frozen-exp-mlkem-1024-enc-decaps/`](../frozen-exp-mlkem-1024-enc-decaps/FROZEN.md)。
