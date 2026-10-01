# vendor/aiv_ntt — ML-DSA-44 Verify Device

来源：自 `probe-f204-aiv-ntt-sign-device-44/vendor/aiv_ntt` 拷贝（含 γ₂=/88 `MlDsaDecompose`）。

本探针 E2 默认路径：**不**调用向量 `MlDsaDecompose` 做 UseHint；INTT 用 Gather 表，
UseHint/w1Encode 走设备 `dsa_gm_verify.hpp` 标量 /88（对齐 `f204_rounding_44`）。
表本身（roots/map）与 keygen/sign-device-44 共用 q/n 几何。
