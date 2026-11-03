/**
 * ML-KEM 批处理 Host↔Device tiling ABI（16 字节，勿改字段序/大小）。
 *
 * 字段：
 *   parameterSet — 512 / 768 / 1024
 *   operation    — 低 8 位 KeyGen/Encaps/Decaps；高位为路径/策略开关位图
 *   batch        — 本轮请求数 B（一次 API 的独立封装/解封装/密钥数）
 *   blocks       — ACL launch block 数，通常 min(B, 物理 AIV 数)
 *
 * 命名空间内辅助：各对象字节长度与 input/output stride，供 Host 打包与核内寻址。
 */
#pragma once
#include <stdint.h>
struct PqcMlkemFlowTiling {
    int32_t parameterSet;
    int32_t operation;
    int32_t batch;
    int32_t blocks;
};
static_assert(sizeof(PqcMlkemFlowTiling) == 16, "ML-KEM flow ABI changed");
#ifndef PQC_MLKEM_TILING_FN
#define PQC_MLKEM_TILING_FN inline constexpr
#endif
namespace pqc_mlkem_flow {
constexpr int kBufferBytes = 8192;
constexpr int kInputCoins = 0, kInputPk = 64, kInputSk = 1632, kInputCt = 4800;
constexpr int kOutputPk = 0, kOutputSk = 1568, kOutputCt = 4736, kOutputSs = 6304;
PQC_MLKEM_TILING_FN int PublicKeyBytes(int p) {
    return 384 * (p == 512 ? 2 : p == 768 ? 3 : 4) + 32;
}
PQC_MLKEM_TILING_FN int SecretKeyBytes(int p) {
    return 768 * (p == 512 ? 2 : p == 768 ? 3 : 4) + 96;
}
PQC_MLKEM_TILING_FN int CiphertextBytes(int p) {
    return p == 512 ? 768 : p == 768 ? 1088 : 1568;
}
PQC_MLKEM_TILING_FN int MatrixStride(int p) {
    const int k = p == 512 ? 2 : p == 768 ? 3 : 4;
    return k * k * 1024;
}
PQC_MLKEM_TILING_FN int InputStride(int p, int op) {
    return op == 0 ? 64 : op == 1 ? 64 + PublicKeyBytes(p) : SecretKeyBytes(p) + CiphertextBytes(p);
}
PQC_MLKEM_TILING_FN int OutputStride(int p, int op) {
    return op == 0 ? PublicKeyBytes(p) + SecretKeyBytes(p) : op == 1 ? CiphertextBytes(p) + 32 : 32;
}
} // namespace pqc_mlkem_flow
