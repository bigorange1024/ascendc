cmake_minimum_required(VERSION 3.16)
project(exp_fips204_mldsa_sign_aiv_ntt_65)

set(TEST_ROOT "${CMAKE_CURRENT_LIST_DIR}")
set(REPO_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../../../../..")
set(KECCAK_INC "${REPO_ROOT}/library/shared/keccak_f1600_kernel")

set(RUN_MODE "cpu" CACHE STRING "cpu/sim/npu")
set(SOC_VERSION "Ascend950PR_9599" CACHE STRING "system on chip type")
set(ASCEND_CANN_PACKAGE_PATH "/usr/local/Ascend/ascend-toolkit/latest"
    CACHE STRING "ASCEND CANN package installation directory")
# SIGN_NTT：aiv=嵌 C-DSA-AIV-NTT Gather 正向（S4 默认）；scalar=S3 对照
set(SIGN_NTT "aiv" CACHE STRING "NTT backend: aiv|scalar")
set(S65_PROBE_CUT "0" CACHE STRING "S65 probe 0=full 1..8=phase")
set(S65_R_U_POINTWISE_VF "0" CACHE STRING "S65-R-u pointwise Mont MulAdd VF 0|1")
set(S65_R_UB_EXPAND_VF "0" CACHE STRING "S65-R-ub ExpandA SHAKE128 VF 0|1")
set(S65_A_CACHE "0" CACHE STRING "S65-B03 cache ExpandA outside reject loop 0|1")
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Debug" CACHE STRING "Build type" FORCE)
endif()
if(CMAKE_INSTALL_PREFIX STREQUAL /usr/local)
    set(CMAKE_INSTALL_PREFIX "${CMAKE_CURRENT_LIST_DIR}/out" CACHE STRING "install" FORCE)
endif()

if(SIGN_NTT STREQUAL "aiv")
    set(SIGN_NTT_AIV_VAL 1)
elseif(SIGN_NTT STREQUAL "scalar")
    set(SIGN_NTT_AIV_VAL 0)
else()
    message(FATAL_ERROR "SIGN_NTT must be aiv|scalar, got: ${SIGN_NTT}")
endif()
message(STATUS "SIGN_NTT=${SIGN_NTT} (SIGN_NTT_AIV=${SIGN_NTT_AIV_VAL})")

set(KERNEL_FILES
    ${TEST_ROOT}/aiv_mldsa_sign_gm.cpp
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
    SIGN_NTT_AIV=${SIGN_NTT_AIV_VAL})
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
