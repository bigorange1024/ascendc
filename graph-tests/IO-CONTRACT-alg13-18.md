# I/O 契约 · FIPS 203 Alg.13–18（双路线必须同构）

> **硬规则（2026-09-14）**  
> 1. cann-ntt 与 aiv-ntt **同一算子**的密码学输入/输出字节布局、文件名语义必须一致。  
> 2. 算子 I/O 必须严格对应 Alg.13–18（`*_internal`），**不是** Alg.19–21 外层。  
> 3. 外层 Alg.19/20 只做 `randombytes`（或测试 fixture）→ 再调对应 internal 算子。  
> 4. **禁止**在算子内核内用 `SEED_D`/`uint32` 再 derand 出 `d`/`z`/`m`；fixture derand 只许在 Host `gen_data`。  
> 5. LUT / NTT 表可因实现路线不同而不同，**不算**密码学 I/O 契约的一部分。

参数默认：ML-KEM-1024（k=4）。

## 契约表

| Alg | 算子 | cann-ntt | aiv-ntt | 密码学 IN | 密码学 OUT |
|-----|------|----------|---------|-----------|------------|
| 13 | PKE.KeyGen | `KG16-pke-keygen-1launch` | `AK-G-pke-keygen` | `d[32]` | `ek_pke[1568]` · `dk_pke[1536]` |
| 14 | PKE.Encrypt | `EN16-encrypt-1launch` | `AE-E-encrypt` | `ek_pke[1568]` · `m[32]` · `r[32]` | `c[1568]` |
| 15 | PKE.Decrypt | `DN16-decrypt-1launch` | `AD-D-decrypt` | `dk_pke[1536]` · `c[1568]` | `m[32]` |
| 16 | KEM.KeyGen_internal | `KK07-kem-keygen-1launch` | `AK-K-kem-keygen` | `d[32]‖z[32]`（`dz.bin` 64B） | `ek_kem[1568]` · `dk_kem[3168]` |
| 17 | KEM.Encaps_internal | `EP07-encaps-1launch` | `AE-P-encaps` | `ek_kem[1568]` · `m[32]` | `c[1568]` · `K[32]` |
| 18 | KEM.Decaps_internal | `DP07-decaps-1launch` | `AD-P-decaps` | `dk_kem[3168]` · `c[1568]` | `K[32]` |

### 文件名规范（Host 落盘）

| 语义 | 文件名 | 备注 |
|------|--------|------|
| d | `d.bin` 或 `dz.bin[0:32]` | 禁止 `seed_d.bin` 表示 uint32 SEED_D |
| z | `dz.bin[32:64]` | 禁止核内从 SEED_D 哈希出 z |
| r（Encrypt 随机性） | `r.bin` | 历史名 `coins.bin` 必须迁到 `r.bin`（或双读过渡后删） |
| m | `m.bin` | Encaps_internal 的 m；Encrypt 明文 |
| ek_pke / dk_pke | `ek_pke.bin` / `dk_pke.bin` | |
| ek_kem / dk_kem | `ek_kem.bin` / `dk_kem.bin` | ek_kem 布局=ek_pke；dk_kem=`dk_pke‖ek‖H(ek)‖z` |
| c / K | `c.bin` / `K.bin` | |

### 外层（非本批算子，仅接口示意）

```text
Alg.19 KeyGen:     (d,z) ← randombytes;  call Alg.16(d‖z)
Alg.20 Encaps:     m ← randombytes;      call Alg.17(ek,m)
Alg.21 Decaps:     call Alg.18(dk,c)     // I/O 与 18 相同
```

切换 cann-ntt / aiv-ntt：**只改调用哪个 internal 实现**，不改外层传参。

## 现状（2026-09-14）

| Alg | 状态 |
|-----|------|
| 13–18 双路线密码学 I/O | **全部 PASS**（cpu+SIM）；见 `/opt/cursor/artifacts/io-align-board.md` |
| KG16 | IN `d[32]` · SIM tick=1026132 |
| KK07 | IN `d‖z` · 标 **Alg.16**（非 19）· SIM tick=1207411 |
| AE-E | `r.bin`（非 coins） |

本地改动未推送；外层 Alg.19/20 仍为 Host 薄壳职责。
