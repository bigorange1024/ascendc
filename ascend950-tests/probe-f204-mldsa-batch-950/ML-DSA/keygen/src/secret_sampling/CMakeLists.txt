# ML-DSA KeyGen 秘密采样 / 噪声 Cube 设备库（libpqc_mldsa_noise_cube_npu.so）
# 源：noise_cube + noise_s2_batch；供 KeyGen 批路径采样 s1/s2。
cmake_minimum_required(VERSION 3.16)
project(mldsa_noise_cube LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_BUILD_TYPE Release)
include(${ASCEND_CANN_PACKAGE_PATH}/tools/tikcpp/ascendc_kernel_cmake/ascendc.cmake)

get_filename_component(PQC_ROOT "${CMAKE_CURRENT_SOURCE_DIR}" ABSOLUTE)

ascendc_library(pqc_mldsa_noise_cube_npu SHARED
    ${PQC_ROOT}/kernels/mldsa_keygen_noise_cube.cpp
    ${PQC_ROOT}/kernels/mldsa_keygen_noise_s2_batch.cpp
)

ascendc_compile_options(pqc_mldsa_noise_cube_npu PRIVATE
    --cce-auto-sync=off
    --cce-long-scbz=true
    --cce-simd-vf-fusion=false
)

ascendc_compile_definitions(pqc_mldsa_noise_cube_npu PRIVATE
    PQC_BATCH_PERMUTATION_MODE=8
    PQC_MATRIX_VECTOR_INIT=1
    PQC_ETA_LUT=0
    PQC_ETA_REGISTER_LUT=1
    PQC_BATCH_REGISTER_PAIR=3
    PQC_ETA_WORD_REGISTER=0
)

target_link_options(pqc_mldsa_noise_cube_npu PRIVATE "-Wl,--enable-new-dtags")
