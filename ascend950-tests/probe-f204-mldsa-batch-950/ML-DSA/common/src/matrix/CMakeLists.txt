# ML-DSA KeyGen/Sign 矩阵批处理设备库（libpqc_mldsa_matrix_npu.so）
# 含 matrix_batch 与 keygen_matrix_fused；供矩阵预展开 / KeyGen 点积使用。
cmake_minimum_required(VERSION 3.16)
project(pqc_selected LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
include(${ASCEND_CANN_PACKAGE_PATH}/tools/tikcpp/ascendc_kernel_cmake/ascendc.cmake)

ascendc_library(pqc_mldsa_matrix_npu SHARED
    "${CMAKE_CURRENT_LIST_DIR}/kernels/mldsa_matrix_batch.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/kernels/mldsa_keygen_matrix_fused.cpp"
)

ascendc_compile_definitions(pqc_mldsa_matrix_npu PRIVATE
    PQC_BATCH_REGISTER_PAIR=4
    PQC_BATCH_PERMUTATION_MODE=8
    PQC_DSA_KEYGEN_PERMUTATION_MODE=0
    PQC_MATRIX_POLY_LAYOUT=3
    PQC_MATRIX_VECTOR_INIT=1
    PQC_MATRIX_SCALAR_OPT=1
    PQC_DSA_MATRIX_DIRECT_ROWS=1
    PQC_DSA_MATRIX_ROW_DOT=1
    PQC_DSA_MATRIX_SAMPLE_GROUPED=1
    PQC_DSA_MATRIX_MIN_ROUND_POLL=0
    PQC_DSA_MATRIX_VECTOR_POLL=0
    PQC_DSA_MATRIX_CURSOR_CARRY=0
    PQC_DSA_MATRIX_CURSOR_FIRST4=0
)

ascendc_compile_options(pqc_mldsa_matrix_npu PRIVATE
    -O2
    --cce-auto-sync=off
    --cce-long-scbz=true
    --cce-simd-vf-fusion=false
)
