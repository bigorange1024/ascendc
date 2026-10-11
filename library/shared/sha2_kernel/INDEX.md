# sha2_kernel — AscendC 公共 SHA-2 算子

对齐 `keccak_f1600_kernel` / `shake_xof_kernel`：设备侧 header-only，供 SLH-DSA-SHA2 与裸哈希探针共用。

| 文件 | 内容 |
|------|------|
| [`sha256_scalar.hpp`](sha256_scalar.hpp) | FIPS 180-4 SHA-256：Compress / OneShot / Update·Final / `SeedState` |
| [`sha512_scalar.hpp`](sha512_scalar.hpp) | FIPS 180-4 SHA-512：同上 |
| [`mgf1.hpp`](mgf1.hpp) | MGF1-SHA-256 / MGF1-SHA-512（FIPS 205 `H_msg`） |
| [`fips205_device_sha2.hpp`](fips205_device_sha2.hpp) | SLH-DSA-SHA2 哈希实例：ADRSc、F/PRF/H/T、HMAC-PRFmsg、Hmsg（256/512 **分函数**，避 ccec `i64=bswap`） |
| [`sha256_mb.hpp`](sha256_mb.hpp) | 实验用 multi-buffer（**非默认**；NPU 已 kill） |

## 与 SHAKE 族差异（实现必守）

| 项 | SHAKE（§11.1） | SHA2（§11.2） |
|----|----------------|---------------|
| 地址 | 完整 32B ADRS | **压缩 ADRSc = 22B** |
| PK.seed | 直接拼接 | **零填充到一块**再吸（`state_seeded`） |
| 128s/f | 全 SHAKE256 | **全 SHA-256** |
| 192/256 s/f | 全 SHAKE256 | **F、PRF → SHA-256**；**H、T、Hmsg、PRFmsg → SHA-512** |
| PRFmsg | SHAKE256 | **HMAC-SHA-256/512** |
| Hmsg | SHAKE256 | **MGF1-SHA-256/512(…)** |

树参数 \((n,h,d,h',a,k,m)\) 与同档 SHAKE **相同**；仅哈希实例不同。对照 liboqs `slh_sha2.c` / `slh_param.h`。

## 探针

- 裸哈希：`ascendc-tests/probe-f205-sha2-toy`
- SLH-DSA-SHA2 端到端：`ascendc-tests/probe-f205-slhdsa-sha2-device`
- SLH-DSA-SHA2 哈希砖（单用例/Batch）：`ascendc-tests/probe-f205-slhdsa-sha2-hash-batch`
