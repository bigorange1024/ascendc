# ML-DSA Sign independent_batch 设备库（libpqc_mldsa_independent_npu.so）
# 编译入口：mldsa_independent.cpp → 裁剪包含 mldsa_flow.cpp。
# MANY_Y=1：Sign 侧多 y 候选优化；与 Verify 树宏配置不同。
cmake_minimum_required(VERSION 3.16)
project(pqc_selected LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
include(${ASCEND_CANN_PACKAGE_PATH}/tools/tikcpp/ascendc_kernel_cmake/ascendc.cmake)

ascendc_library(pqc_mldsa_independent_npu SHARED
    "${CMAKE_CURRENT_LIST_DIR}/kernels/mldsa_independent.cpp"
)

ascendc_compile_definitions(pqc_mldsa_independent_npu PRIVATE
    PQC_MLDSA_MANY_Y=1
    PQC_MLDSA_SPARSE_VERIFY=0
    PQC_MLDSA_REGISTER_NTT=0
    PQC_MLDSA_FUSED_DOT=1
    PQC_MLDSA_DIRECT_CHALLENGE=1
    PQC_MLDSA_VECTOR_IO=1
    PQC_MLDSA_SPARSE_WINDOW=1
    PQC_MLDSA_LAZY_DOT=1
    PQC_MLDSA_MONT_NTT=2
    PQC_MLDSA_REGISTER_NTT_MASK=3
    PQC_SINGLE_THETA_TREE=0
    PQC_MLDSA_DUAL_Y=1
    PQC_MLDSA_QUAD_Y=1
)

ascendc_compile_options(pqc_mldsa_independent_npu PRIVATE
    --cce-auto-sync=off
    --cce-long-scbz=true
    --cce-simd-vf-fusion=true
)
