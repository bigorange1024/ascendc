/**
 * ML-DSA Sign 设备侧独立批处理翻译单元入口。
 *
 * 作用：通过 PQC_MLDSA_INDEPENDENT_ONLY 裁剪 mldsa_flow.cpp，编成
 *       libpqc_mldsa_independent_npu.so（build.json target: pqc_mldsa_independent_npu）。
 * 语义：跨请求 batch 吞吐；Host 由 pqc_mldsa_npu_execute_batch 调度。
 * 背景：与本仓 910 aiv-ntt-shard（单用例分片）不同路线，禁止混并。
 */
// Reuse the exact ML-DSA arithmetic and codecs in a separate device translation
// unit. Explicit pipe barriers order all transfers and vector operations here.
#define PQC_MLDSA_INDEPENDENT_ONLY 1
#include "mldsa_flow.cpp"
