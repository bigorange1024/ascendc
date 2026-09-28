# FAQ：ML-KEM external vs internal，以及 liboqs 怎么处理随机性

**日期**：2026-09-28  
**用途**：以后再问「算子是 KeyGen 还是 KeyGen_internal？改成非 internal 要加什么？liboqs 怎么做？」→ **先读本文**。  
**相关**：[`F203-KEM-Alg19-KeyGen设备全链技术总结.md`](F203-KEM-Alg19-KeyGen设备全链技术总结.md) · [`F203-KEM-Alg20-Encaps设备全链技术总结.md`](F203-KEM-Alg20-Encaps设备全链技术总结.md)

---

## 1. 一句话

| FIPS 203 | 随机性 | 本仓当前 stable / 满核探针 |
|----------|--------|---------------------------|
| **Alg.16 `KeyGen_internal(d,z)`** | 调用方给定 `d‖z`（64B） | **是（主交付）**：入 `dz.bin` |
| **Alg.19 `ML-KEM.KeyGen()`** | 先采样 `d,z ←$ B^32`，再调 Alg.16 | 历史有 Alg.19 探针；**非**当前 aiv/cube multi-inst 主路径 |
| **Alg.17 `Encaps_internal(ek,m)`** | 调用方给定 `m`（32B） | Encaps stable：入 `m`（见 Alg.20 note） |
| **Alg.20 `ML-KEM.Encaps(ek)`** | 先采样 `m ←$ B^32`，再调 Alg.17 | 外层多一步 RNG |

「改成非 internal」= 在已有 internal 核外包一层：**核上（或同 launch 内）生成随机种子字节**，再喂给现有 internal 逻辑。密码学主体不变。

---

## 2. liboqs 怎么拆（与 FIPS 对齐）

源码锚点（mlkem-native，例 1024 ref）：

`thirdparty/liboqs/src/kem/ml_kem/mlkem-native_ml-kem-1024_ref/mlkem/src/kem.c`

### KeyGen

```text
crypto_kem_keypair(pk, sk):
    coins[64] ← mlk_randombytes(...)     # → OQS_randombytes（系统/DRBG）
    crypto_kem_keypair_derand(pk, sk, coins)
    zeroize(coins)

crypto_kem_keypair_derand(pk, sk, coins[64]):
    # coins = d ‖ z ；语义 ≈ KeyGen_internal
    indcpa_keypair_derand(...);
    拼 dk = dk_pke ‖ ek ‖ H(ek) ‖ z
```

对外 API：

- `OQS_KEM_*_keypair` → 上面的 `keypair`（**带 RNG**）
- `OQS_KEM_*_keypair_derand(seed64)` → `keypair_derand`（**无 RNG**，本仓 golden/夹具主要用这个）

### Encaps

```text
crypto_kem_enc(ct, ss, pk):
    coins[32] ← randombytes
    crypto_kem_enc_derand(ct, ss, pk, coins)   # coins = m
    zeroize(coins)

crypto_kem_enc_derand(...):
    # ≈ Encaps_internal(ek, m)
    H(ek); G(m‖h) → (K‖r); Encrypt(ek,m,r) → c
```

- `OQS_KEM_*_encaps` → 带 RNG  
- `OQS_KEM_*_encaps_derand(m)` → 本仓 `scripts/liboqs_kem_ref` / fixture 对拍路径

**要点**：liboqs **没有**把 RNG 编进格点算术；external = `randombytes` + internal/derand。对拍永远走 **derand**，避免 nondeterministic TRNG。

---

## 3. 本仓现状（避免混淆）

| 路径 | 实际契约 |
|------|----------|
| `examples/stable/.../kem-keygen-*`、`probe-f203-*-multi-inst-kem-keygen*` | **Alg.16**：Host/夹具写 `dz=d‖z`；设备跑 internal |
| `scripts/liboqs_kem_ref` / `liboqs_kem_fixture.py` | **`keypair_derand` / `encaps_derand`** |
| `pass-fix-…-alg19-kem-keygen-device`（history） | 曾按 **Alg.19** 做：设备从 `seed_d` **derand 出 d/z**（可复现），再 internal；**不是**真 TRNG |

夹具里的 `SEED_D → d/z`（`derand_bytes_from_seed`）是 **测试可复现**，代数上仍是「给定 coins 的 derand」，对应 liboqs `*_derand`，**不是**生产环境 `OQS_randombytes`。

---

## 4. 若要把 KeyGen/Encaps「改成非 internal」

增量（概念上）：

1. **保留**现有 `KeyGen_internal` / `Encaps_internal` 设备核不动。  
2. **同 launch 前缀**增加：
   - KeyGen：采样或派生 `d,z`（真随机 / 或可复现 seed→coins，产品策略另定）
   - Encaps：采样或派生 `m`
3. 立刻调用现有 internal；**禁止**把 `d/z/m` D2H 落盘（历史 Alg.19 用户约束）。  
4. Golden：仍用 liboqs `*_derand`；测「带 RNG 的 external」只能查接口形态或固定 DRBG 种子，无法与真 TRNG 字节对拍。

**不算**「非 internal」的东西：Host 预计算 `Â`、NTT、CBD 等——那是另一条禁令；与 RNG 外壳无关。

---

## 5. 和 ML-DSA Sign 的类比（备忘）

| | derand / internal | external |
|--|-------------------|----------|
| KEM KeyGen | `KeyGen_internal(d,z)` / `keypair_derand` | `KeyGen()` / `keypair` = RNG + internal |
| KEM Encaps | `Encaps_internal(ek,m)` / `encaps_derand` | `Encaps(ek)` = RNG + internal |
| DSA Sign | `Sign_internal(sk,M',rnd)` | `Sign` = 采 `rnd`（或确定性全 0）+ internal |

DSA 设备 e2e 应对齐 **`Sign_internal`**（与当前 KEM stable 同层）；是否再包一层采 `rnd` = 是否做「非 internal」，与 KEM 同一问题。

---

## 6. 「32 随机字节」liboqs 怎么来的？AI Core 上怎么做？

### 6.1 liboqs：**不在**算法核 / GPU / NPU 上采熵

调用链（CPU 用户态）：

```text
crypto_kem_enc / keypair
  → mlk_randombytes(buf, 32|64)
  → OQS_randombytes(...)
  → 默认之一：
       OQS_randombytes_openssl  → OpenSSL RAND_bytes
       OQS_randombytes_system   → Linux: getentropy /dev/urandom
                                 Apple: arc4random_buf
                                 Windows: BCryptGenRandom
  → 也可 OQS_randombytes_custom_algorithm(...) 换成自家 DRBG
```

源码：`thirdparty/liboqs/src/common/rand/rand.c`  
嵌入式构建若无 system RNG，会直接报错，要求你挂 custom。

**结论**：liboqs 的「随机」= **主机 OS/密码库熵源**，与 ML-KEM 格运算库完全解耦。它**没有**「在 AI Core 上生成 32B」的实现可抄。

### 6.2 Ascend AI Core 上：本仓现状与可选路径

本仓库 **没有** AscendC 内置 TRNG API 的交付用法。历史 Alg.19 探针做的是：

```text
Host 只给 seed_d（4B，可复现）
  → 设备 UB：d ← SHA3(域分离‖seed_d)     // DerandFromSeedD
  → 设备 UB：z ← SHA3(另一域分离‖seed_d) // DerandZFromSeedD
  → 再跑 KeyGen_internal(d,z)
```

这是 **确定性派生（DRBG/KDF 形态）**，便于对拍；**不是**硬件真随机。

若产品要「核上看到 32B 随机再进 internal」，工程上通常只有这几类（需产品/安全定策略）：

| 方案 | 谁出熵 | 核上做什么 | 与 liboqs 对拍 |
|------|--------|------------|----------------|
| **A. Host 喂满 coins** | Host：`getrandom`/TRNG → H2D `d‖z` 或 `m` | 直接 internal（当前 stable） | `*_derand` 完美对拍 |
| **B. Host 喂短 seed，核上展开** | Host：少量熵或定点 `seed_d` | SHA3/SHAKE 域分离 → 32/64B（Alg.19 历史路径） | 固定 seed 可对拍；真随机 seed 则只能对「同 seed 的 derand」 |
| **C. 核上真 TRNG** | 片上/驱动 TRNG（若平台提供） | 读 TRNG 填 32B 再 internal | **无法**与 liboqs 字节对拍；只能测接口/统计 |
| **D. 核上 DRBG，Host 只注入熵一次** | Host 熵 → 设备状态 | 设备 CTR-DRBG/SHAKE-DRBG 吐 32B | 同 B |

**推荐默认（与 liboqs 同构）**：随机性留在 **Host（或安全元件）**，设备只跑 **internal/derand**；所谓「非 internal 算子」若必须做，优先 **A 或 B**，不要假设 AI Core 自带与 `getentropy` 等价的东西。

---

## 7. 修订

| 日期 | 变更 |
|------|------|
| 2026-09-28 | 初稿：回答 external vs internal + liboqs RNG/derand；锚定当前 stable=Alg.16 |
| 2026-09-28 | §6：liboqs 32B 来自 OS/OpenSSL；AI Core 无现成 TRNG，对照 Alg.19 derand 与可选路径 |
