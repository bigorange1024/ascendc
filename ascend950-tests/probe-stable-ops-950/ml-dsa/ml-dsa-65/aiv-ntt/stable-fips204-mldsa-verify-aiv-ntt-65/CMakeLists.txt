cmake_minimum_required(VERSION 3.16)
project(exp_fips204_mldsa_verify_aiv_ntt_65)

set(TEST_ROOT "${CMAKE_CURRENT_LIST_DIR}")
set(REPO_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../../../../..")
set(KECCAK_INC "${REPO_ROOT}/library/shared/keccak_f1600_kernel")

set(RUN_MODE "cpu" CACHE STRING "cpu/sim/npu")
set(SOC_VERSION "Ascend950PR_9599" CACHE STRING "system on chip type")
set(ASCEND_CANN_PACKAGE_PATH "/usr/local/Ascend/ascend-toolkit/latest"
    CACHE STRING "ASCEND CANN package installation directory")
# VERIFY_NTT：默认 aiv=嵌 Gather（V3 优化波）；scalar=A/B 对照
set(VERIFY_NTT "aiv" CACHE STRING "NTT backend: aiv|scalar")
# VERIFY_EXP：单核 SIM 优化矩阵（见 docs/notes/...单核优化SIM矩阵.md）
set(VERIFY_EXP "baseline" CACHE STRING
    "baseline|pw_v2b|pw_v2a|pack_w1|chknorm|expanda_pre|combo")
set(S65VFY_PROBE_CUT "0" CACHE STRING "S65VFY-B01 early-exit probe 0=full 1..3=phase")
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Debug" CACHE STRING "Build type" FORCE)
endif()
if(CMAKE_INSTALL_PREFIX STREQUAL /usr/local)
    set(CMAKE_INSTALL_PREFIX "${CMAKE_CURRENT_LIST_DIR}/out" CACHE STRING "install" FORCE)
endif()

if(VERIFY_NTT STREQUAL "aiv")
    if(NOT EXISTS "${TEST_ROOT}/include/aiv_ntt_fwd.hpp")
        message(FATAL_ERROR "VERIFY_NTT=aiv requires include/aiv_ntt_fwd.hpp")
    endif()
    set(VERIFY_NTT_AIV_VAL 1)
elseif(VERIFY_NTT STREQUAL "scalar")
    set(VERIFY_NTT_AIV_VAL 0)
else()
    message(FATAL_ERROR "VERIFY_NTT must be aiv|scalar, got: ${VERIFY_NTT}")
endif()

set(VERIFY_EXP_PW_V2B_VAL 0)
set(VERIFY_EXP_PW_V2A_VAL 0)
set(VERIFY_EXP_PACK_W1_VAL 0)
set(VERIFY_EXP_CHKNORM_VAL 0)
set(VERIFY_EXP_EXPANDA_PRE_VAL 0)
if(VERIFY_EXP STREQUAL "baseline")
elseif(VERIFY_EXP STREQUAL "pw_v2b")
    set(VERIFY_EXP_PW_V2B_VAL 1)
elseif(VERIFY_EXP STREQUAL "pw_v2a")
    set(VERIFY_EXP_PW_V2A_VAL 1)
elseif(VERIFY_EXP STREQUAL "pack_w1")
    set(VERIFY_EXP_PACK_W1_VAL 1)
elseif(VERIFY_EXP STREQUAL "chknorm")
    set(VERIFY_EXP_CHKNORM_VAL 1)
elseif(VERIFY_EXP STREQUAL "expanda_pre")
    set(VERIFY_EXP_EXPANDA_PRE_VAL 1)
elseif(VERIFY_EXP STREQUAL "combo")
    # 结案后按 ADOPT 子集改此处；初值 = 仅已 ADOPT 的 E2（无新因子）
    # 占位：实验回填后更新
else()
    message(FATAL_ERROR "VERIFY_EXP invalid: ${VERIFY_EXP}")
endif()
if(VERIFY_NTT STREQUAL "scalar" AND NOT VERIFY_EXP STREQUAL "baseline")
    message(FATAL_ERROR "VERIFY_EXP≠baseline requires VERIFY_NTT=aiv")
endif()
message(STATUS "VERIFY_NTT=${VERIFY_NTT} VERIFY_EXP=${VERIFY_EXP} (pw_v2b=${VERIFY_EXP_PW_V2B_VAL} pw_v2a=${VERIFY_EXP_PW_V2A_VAL} pack_w1=${VERIFY_EXP_PACK_W1_VAL} chknorm=${VERIFY_EXP_CHKNORM_VAL} expanda_pre=${VERIFY_EXP_EXPANDA_PRE_VAL})")

set(KERNEL_FILES
    ${TEST_ROOT}/aiv_mldsa_verify_gm.cpp
)
set(CUSTOM_ASCEND310P_LIST "Ascend310P1" "Ascend310P3")

if("${RUN_MODE}" STREQUAL "cpu")
    include(cmake/cpu_lib.cmake)
elseif("${RUN_MODE}" STREQUAL "sim" OR "${RUN_MODE}" STREQUAL "npu")
    include(cmake/npu_lib.cmake)
else()
    message(FATAL_ERROR "invalid RUN_MODE: ${RUN_MODE}")
endif()

add_executable(ascendc_kernels_bbit ${TEST_ROOT}/main.cpp)
target_include_directories(ascendc_kernels_bbit PRIVATE
    ${TEST_ROOT} ${TEST_ROOT}/include ${KECCAK_INC})
target_compile_options(ascendc_kernels_bbit PRIVATE
    $<BUILD_INTERFACE:$<$<STREQUAL:${RUN_MODE},cpu>:-g>>
    -O2 -std=c++17 -D_GLIBCXX_USE_CXX11_ABI=0 -Wall)
target_compile_definitions(ascendc_kernels_bbit PRIVATE
    $<$<BOOL:$<IN_LIST:${SOC_VERSION},${CUSTOM_ASCEND310P_LIST}>>:CUSTOM_ASCEND310P>
    $<$<STREQUAL:${RUN_MODE},cpu>:ASCENDC_CPU_DEBUG>
    SOC_VERSION="${SOC_VERSION}"
    VERIFY_NTT_AIV=${VERIFY_NTT_AIV_VAL}
    VERIFY_EXP_PW_V2B=${VERIFY_EXP_PW_V2B_VAL}
    VERIFY_EXP_PW_V2A=${VERIFY_EXP_PW_V2A_VAL}
    VERIFY_EXP_PACK_W1=${VERIFY_EXP_PACK_W1_VAL}
    VERIFY_EXP_CHKNORM=${VERIFY_EXP_CHKNORM_VAL}
    VERIFY_EXP_EXPANDA_PRE=${VERIFY_EXP_EXPANDA_PRE_VAL})
target_link_libraries(ascendc_kernels_bbit PRIVATE
    $<BUILD_INTERFACE:$<$<OR:$<STREQUAL:${RUN_MODE},npu>,$<STREQUAL:${RUN_MODE},sim>>:host_intf_pub>>
    $<BUILD_INTERFACE:$<$<STREQUAL:${RUN_MODE},cpu>:ascendcl>>
    ascendc_kernels_${RUN_MODE}
    tiling_api register platform ascendalog unified_dlog dl)

if("${RUN_MODE}" STREQUAL "sim")
    set(_ASCENDC_SIM_LIB "${ASCEND_CANN_PACKAGE_PATH}/tools/simulator/${SOC_VERSION}/lib")
    target_link_directories(ascendc_kernels_bbit PRIVATE ${_ASCENDC_SIM_LIB})
    target_link_options(ascendc_kernels_bbit PRIVATE
        "-Wl,-rpath-link,${_ASCENDC_SIM_LIB}" "-Wl,-rpath,${_ASCENDC_SIM_LIB}")
endif()

install(TARGETS ascendc_kernels_bbit RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
