/**
 * ML-DSA Verify 设备侧独立批处理翻译单元（同 Sign：裁剪 mldsa_flow.cpp）。
 * build.json target: pqc_mldsa_independent_npu。
 */
// Reuse the exact ML-DSA arithmetic and codecs in a separate device translation
// unit. Explicit pipe barriers order all transfers and vector operations here.
#define PQC_MLDSA_INDEPENDENT_ONLY 1
#include "mldsa_flow.cpp"
