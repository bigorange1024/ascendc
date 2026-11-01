# library/shared — 探针共用代码

| 路径 | 内容 |
|------|------|
| [`ascendc_build_mode.hpp`](ascendc_build_mode.hpp) | **全仓强制** CPU/SIM 与 SIM host 选项入口（见下） |
| [`f203_mod_q/`](f203_mod_q/) | Kyber q=3329 向量 Barrett mod 与模加（`mod_q_vec.hpp`、`mod_q_add.hpp`） |
| [`f204_mod_q/`](f204_mod_q/) | **ML-DSA** q=8380417 Host 标量（`mod_q_params.hpp`、`mod_q_host.hpp`；reduce32/Montgomery）；探针 [`probe-f204-mod-q-host`](../../ascendc-tests/probe-f204-mod-q-host/)；**≠** f203 |
| [`f204_sample_keygen/`](f204_sample_keygen/) | **ML-DSA-87 ExpandS** Host（η=2；`params.hpp`、`expand_s_host.hpp`）；探针 [`probe-f204-aiv-ntt-sample-keygen`](../../ascendc-tests/probe-f204-aiv-ntt-sample-keygen/)（**aiv-ntt 路线**命名） |
| [`f204_sample_keygen_44/`](f204_sample_keygen_44/) | **ML-DSA-44 ExpandS** Host（η=2 · `(k,ℓ)=(4,4)`）；与 87 目录**分立**；探针 [`probe-f204-aiv-ntt-sample-keygen-44`](../../ascendc-tests/probe-f204-aiv-ntt-sample-keygen-44/) |
| [`f204_sample_keygen_65/`](f204_sample_keygen_65/) | **ML-DSA-65 ExpandS** Host（**η=4** · `(6,5)`）；分立；探针 [`probe-f204-aiv-ntt-sample-keygen-65`](../../ascendc-tests/probe-f204-aiv-ntt-sample-keygen-65/) |
| [`f204_pack_key/`](f204_pack_key/) | **ML-DSA-87 pk/sk pack** Host；探针 [`probe-f204-aiv-ntt-pack-key`](../../ascendc-tests/probe-f204-aiv-ntt-pack-key/) |
| [`f204_pack_key_44/`](f204_pack_key_44/) | **ML-DSA-44 pk/sk pack** Host（pk=1312 sk=2560）；与 87 **分立**；探针 [`probe-f204-aiv-ntt-pack-key-44`](../../ascendc-tests/probe-f204-aiv-ntt-pack-key-44/) |
| [`f204_pack_key_65/`](f204_pack_key_65/) | **ML-DSA-65 pk/sk pack** Host（η=4；pk=1952 sk=4032）；分立；探针 [`probe-f204-aiv-ntt-pack-key-65`](../../ascendc-tests/probe-f204-aiv-ntt-pack-key-65/) |
| [`f204_rounding/`](f204_rounding/) | **ML-DSA-87 rounding** Host（Decompose/HighBits/LowBits/MakeHint/UseHint/Power2Round；γ₂=(q−1)/32）；探针 [`probe-f204-aiv-ntt-rounding`](../../ascendc-tests/probe-f204-aiv-ntt-rounding/) |
| [`f204_rounding_44/`](f204_rounding_44/) | **ML-DSA-44 rounding** Host（γ₂=(q−1)/88）；探针 [`probe-f204-aiv-ntt-rounding-44`](../../ascendc-tests/probe-f204-aiv-ntt-rounding-44/) |
| [`f204_pack_sig/`](f204_pack_sig/) | **ML-DSA-87 sig/w1/hint pack** Host；探针 [`probe-f204-aiv-ntt-pack-sig`](../../ascendc-tests/probe-f204-aiv-ntt-pack-sig/) |
| [`f204_pack_sig_44/`](f204_pack_sig_44/) | **ML-DSA-44 PackSig** Host（σ=2420 · γ₁=2¹⁷ · POLYZ=576 · POLYW1=192）；与 87/65 分立；探针 [`probe-f204-aiv-ntt-pack-sig-44`](../../ascendc-tests/probe-f204-aiv-ntt-pack-sig-44/) |
| [`f204_pack_sig_65/`](f204_pack_sig_65/) | **ML-DSA-65 PackSig** Host（σ=3309）；与 87 分立；探针 [`probe-f204-aiv-ntt-pack-sig-65`](../../ascendc-tests/probe-f204-aiv-ntt-pack-sig-65/) |
| [`f204_expand_mask/`](f204_expand_mask/) | **ML-DSA-87 ExpandMask** Host（γ₁=2¹⁹）；探针 [`probe-f204-aiv-ntt-expand-mask`](../../ascendc-tests/probe-f204-aiv-ntt-expand-mask/) |
| [`f204_expand_mask_44/`](f204_expand_mask_44/) | **ML-DSA-44 ExpandMask** Host（γ₁=2¹⁷ · ℓ=4）；与 87/65 分立；探针 [`probe-f204-aiv-ntt-expand-mask-44`](../../ascendc-tests/probe-f204-aiv-ntt-expand-mask-44/) |
| [`f204_sample_in_ball/`](f204_sample_in_ball/) | **ML-DSA-87 SampleInBall** Host（τ=60）；探针 [`probe-f204-aiv-ntt-sample-in-ball`](../../ascendc-tests/probe-f204-aiv-ntt-sample-in-ball/) |
| [`f204_sample_in_ball_44/`](f204_sample_in_ball_44/) | **ML-DSA-44 SampleInBall** Host（τ=39 · ĉ=32）；与 87/65 分立；探针 [`probe-f204-aiv-ntt-sample-in-ball-44`](../../ascendc-tests/probe-f204-aiv-ntt-sample-in-ball-44/) |
| [`f204_expand_a/`](f204_expand_a/) | **ML-DSA-87 ExpandA** Host（SHAKE128+rej_uniform）；探针 [`probe-f204-aiv-ntt-expand-a`](../../ascendc-tests/probe-f204-aiv-ntt-expand-a/) |
| [`f204_expand_a_44/`](f204_expand_a_44/) | **ML-DSA-44 ExpandA** Host（(4,4)）；与 87/65 分立；探针 [`probe-f204-aiv-ntt-expand-a-44`](../../ascendc-tests/probe-f204-aiv-ntt-expand-a-44/) |
| [`f204_sign_internal/`](f204_sign_internal/) | **ML-DSA-87 Sign_internal** Host API（S2 vendor-backed）；探针 [`probe-f204-aiv-ntt-sign-host`](../../ascendc-tests/probe-f204-aiv-ntt-sign-host/) |
| [`f204_sign_internal_44/`](f204_sign_internal_44/) | **ML-DSA-44 Sign_internal** Host API（σ=2420）；与 87/65 分立；探针 [`probe-f204-aiv-ntt-sign-host-44`](../../ascendc-tests/probe-f204-aiv-ntt-sign-host-44/) |
| [`f204_sign_internal_65/`](f204_sign_internal_65/) | **ML-DSA-65 Sign_internal** Host API；探针 [`probe-f204-aiv-ntt-sign-host-65`](../../ascendc-tests/probe-f204-aiv-ntt-sign-host-65/) |
| [`f204_verify_internal/`](f204_verify_internal/) | **ML-DSA-87 Verify_internal** Host API；探针 [`probe-f204-aiv-ntt-verify-host`](../../ascendc-tests/probe-f204-aiv-ntt-verify-host/) |
| [`f204_verify_internal_44/`](f204_verify_internal_44/) | **ML-DSA-44 Verify_internal** Host API（pk=1312 σ=2420 · ĉ=32）；与 87/65 分立；探针 [`probe-f204-aiv-ntt-verify-host-44`](../../ascendc-tests/probe-f204-aiv-ntt-verify-host-44/) |
| [`f204_verify_internal_65/`](f204_verify_internal_65/) | **ML-DSA-65 Verify_internal** Host API；探针 [`probe-f204-aiv-ntt-verify-host-65`](../../ascendc-tests/probe-f204-aiv-ntt-verify-host-65/) |
| [`f203_unified_round/`](f203_unified_round/) | FIPS 203 **统一整数** Compress/Decompress 设备头（`C=41285357`；Compress **int32 limb** 向量、Decompress int32 向量）；探针见 [`exp-fips203-compress-unified-int-vec-k4`](../../examples/incubating/ml-kem/ml-kem-1024/exp-fips203-compress-unified-int-vec-k4/) / [`exp-fips203-decompress-unified-int-vec-k4`](../../examples/incubating/ml-kem/ml-kem-1024/exp-fips203-decompress-unified-int-vec-k4/) |
| [`f203_byte_codec/`](f203_byte_codec/) | ByteDecode₁₂ 等设备侧编解码辅助 |
| [`shake_xof_kernel/`](shake_xof_kernel/) | SHAKE128/256 XOF：`KernelShakeGeneral`（**LocalTensor I/O only**） |
| [`keccak_f1600_kernel/`](keccak_f1600_kernel/) | Keccak-f[1600] 置换（device header-only）+ **`fips203_device_sha3.hpp`**（AI Core 标量 SHA3-256/512、SHAKE256；语义对齐 tiny_sha3） |
| [`sha2_kernel/`](sha2_kernel/) | **SHA-256/512** 标量 + MGF1 + **`fips205_device_sha2.hpp`**（SLH-DSA-SHA2：ADRSc / state_seeded / HMAC-PRFmsg）；探针 [`probe-f205-sha2-toy`](../../ascendc-tests/probe-f205-sha2-toy/) · [`probe-f205-slhdsa-sha2-device`](../../ascendc-tests/probe-f205-slhdsa-sha2-device/) · [`probe-f205-slhdsa-sha2-hash-batch`](../../ascendc-tests/probe-f205-slhdsa-sha2-hash-batch/) |
| [`f205_slhdsa_internal/`](f205_slhdsa_internal/) | **FIPS 205 SLH-DSA internal** Host 契约：`params.hpp` / `host_io.hpp`（KeyGen/Sign/Verify_internal；消息超长拒绝；无外部 RNG API）；登记表 [`docs/specs/fips205-slhdsa-internal-baseline-registry.md`](../../docs/specs/fips205-slhdsa-internal-baseline-registry.md) |
| [`fips203_host_rng/`](fips203_host_rng/) | Host `SEED_D` / `m` / `coins`：**定点** `SEED_D=` 可覆盖；默认 SHA3/SHAKE 派生（examples PKE/KEM 正确性后用例） |
| [`fips203_se_sample/`](fips203_se_sample/) | FIPS 203 采样参考 C + **`golden_se_sampling.py`**（`sample_poly_cbd2` / **`sample_poly_cbd3`**；`SEED_D`→`src` Host golden） |
| [`f203_kem_ref/`](f203_kem_ref/) | **KEM 层 golden 后端** `kem_ref.py`：KeyGen/Encaps/Decaps 与密钥对自举；**liboqs 优先，缺失回落**仓内已验证 PKE golden + SHA3（`KEM_GOLDEN_BACKEND=python` 强制回落、`KEM_GOLDEN_CROSS=1` 两路互校）。供无 thirdparty 的实机跑 KEM 用例 |
| [`acl_session/`](acl_session/) | Host **`DeviceGuard`**：`aclInit` 后早退 / SIGINT / SIGTERM 必 `ResetDevice`+`Finalize`，减轻「挂死杀进程 → 同卡后续全挂」的驱动残留污染 |
| [`merged_kyber_fixed_poly.py`](merged_kyber_fixed_poly.py) | Kyber 固定 poly 脚本 |
| [`stage2_debug_print.hpp`](stage2_debug_print.hpp) | Stage2 调试打印 |

## `ascendc_build_mode.hpp` — 全仓编译 / SIM host 选项（强制）

**定稿**：[docs/notes/AscendC-CPU与SIM实现分叉开发指南.md](../../docs/notes/AscendC-CPU与SIM实现分叉开发指南.md)

| 类型 | 写法 | 禁止 |
|------|------|------|
| **平台（编译期）** | `#include "ascendc_build_mode.hpp"` → `ASCENDC_BUILD_CPU` / `ASCENDC_BUILD_SIM` | per-probe 编译宏分叉 host |
| **SIM host 拓扑（运行时）** | `ASCENDC_SIM_HOST_MODE=<登记取值>`；main 用 `ascendc::SimHostModeIs` 或 helper | `F203_FEAS_*`、`KEM_DECAPS_SIM_2SESSION` 等新 env |
| **算法变体** | CMake `CACHE` + `target_compile_definitions`（CPU/SIM 同值） | 用 env 在 CPU/SIM 切 launch |

**已登记 SIM host 取值**（§3.3）：`phased_launch`（encrypt-compute）· `decaps_2session` / `decaps_1session`（kem-decaps）。  
**新探针**：在指南 §3.3 追加一行后再写 `run.sh` 默认 export。

**CMake**：host 需 `#include` 本头时，在对应 `CMakeLists.txt` 增加 `${REPO_ROOT}/library/shared` 到 include 路径。

## shake_xof_kernel API

- **`KernelShakeGeneral::Init(x, lengths, y, staging32, tiling*)`** — 全部 UB；`staging32` ≥ `SHAKE_XOF_STAGING_BYTES`（32B）
- **`shake_ub_helpers.hpp`**：`FillShakeTilingUb`、`FillShakeRowUb`、`RunKernelShakeGeneralUb`（内嵌调用走 **`ProcessInline`**，不受外层 `blockDim` 影响；独立多核 launch 用 `Process()`）
- 块 I/O：32B 用 **uint64 块**（4×/32B）；SIM 上不用 UB→UB `DataCopy` 写 y（见 qa/2026-06-23 §15.1）
- **禁止**在 shake 热路径使用 GM 搬运 x/y；集成用例单 TPipe 直连 UB。
- **toy 参考**：各 `pass-shake*-toy/*_toy_ub.hpp`（UB 自检 + `auto_gen/toy_active_case.h`），非共享库内 GM 桥接。
