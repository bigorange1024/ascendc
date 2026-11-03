/**
 * ML-DSA independent_batch 设备 .so 编译入口。
 *
 * 定义 PQC_MLDSA_INDEPENDENT_ONLY 后 #include mldsa_flow.cpp，
 * 裁剪出仅含独立请求批入口的目标，供 build.json 重编。
 */
// Reuse the exact ML-DSA arithmetic and codecs in a separate device translation
// unit. Explicit pipe barriers order all transfers and vector operations here.
#define PQC_MLDSA_INDEPENDENT_ONLY 1
#include "mldsa_flow.cpp"
