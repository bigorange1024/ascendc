# ML-KEM Encaps/KeyGen 快速路径设备库（libpqc_mlkem_tune_npu.so）
# 入口源：kernels/mlkem_encaps_main.cpp；由 pqc.py build / build.json 驱动。
# 注意：只重编设备 .so，不重链 Host 吞吐 ELF。
cmake_minimum_required(VERSION 3.16)
project(pqc_selected LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
include(${ASCEND_CANN_PACKAGE_PATH}/tools/tikcpp/ascendc_kernel_cmake/ascendc.cmake)

ascendc_library(pqc_mlkem_tune_npu SHARED
    "${CMAKE_CURRENT_LIST_DIR}/kernels/mlkem_encaps_main.cpp"
)

ascendc_compile_definitions(pqc_mlkem_tune_npu PRIVATE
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
)

ascendc_compile_options(pqc_mlkem_tune_npu PRIVATE
    -O2
    --cce-auto-sync=off
    --cce-long-scbz=true
    --cce-simd-vf-fusion=false
)
