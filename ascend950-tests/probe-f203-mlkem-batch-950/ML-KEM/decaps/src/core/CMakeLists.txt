# ML-KEM Decaps（含 encnoise/matrix/decrypt/select）设备库
# 产出：libpqc_mlkem_encnoise_npu.so；供 Decaps 流程 LD_PRELOAD / runtime 加载。
cmake_minimum_required(VERSION 3.16)
project(pqc_selected LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
include(${ASCEND_CANN_PACKAGE_PATH}/tools/tikcpp/ascendc_kernel_cmake/ascendc.cmake)

ascendc_library(pqc_mlkem_encnoise_npu SHARED
    "${CMAKE_CURRENT_LIST_DIR}/kernels/mlkem_encaps_prepare.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/kernels/mlkem_encaps_noise.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/kernels/mlkem_encaps_main.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/kernels/mlkem_encaps_noise_cube.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/kernels/mlkem_matrix_batch.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/kernels/mlkem_decaps_decrypt.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/kernels/mlkem_decaps_select.cpp"
)

ascendc_compile_definitions(pqc_mlkem_encnoise_npu PRIVATE
    PQC_BATCH_REGISTER_PAIR=3
    PQC_ETA_WORD_REGISTER=0
    PQC_BATCH_PERMUTATION_MODE=8
    PQC_MLKEM_FUSED_DOT=1
    PQC_MLKEM_REGISTER_NTT=0
    PQC_MLKEM_REGISTER_NTT_MASK=3
    PQC_MLKEM_KEYGEN_HASH_PIPELINE=1
    PQC_SINGLE_THETA_TREE=0
    PQC_NOISE_CUBE_PIPELINE=1
    PQC_MATRIX_POLY_LAYOUT=3
    PQC_MATRIX_VECTOR_INIT=1
    PQC_MLKEM_MATRIX_GROUPED_SAMPLE=1
    PQC_MLKEM_MATRIX_BURST_STORE=1
    PQC_PIPELINE_VARIANT=0
)

ascendc_compile_options(pqc_mlkem_encnoise_npu PRIVATE
    -O2
    --cce-auto-sync=off
    --cce-long-scbz=true
    --cce-simd-vf-fusion=false
)
