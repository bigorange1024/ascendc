cmake_minimum_required(VERSION 3.16)
project(probe_f204_aiv_ntt_arith_vec)

set(TEST_ROOT "${CMAKE_CURRENT_LIST_DIR}")
set(REPO_ROOT "${CMAKE_CURRENT_LIST_DIR}/../..")

set(RUN_MODE "cpu" CACHE STRING "cpu/sim/npu")
set(SOC_VERSION "Ascend910B4" CACHE STRING "system on chip type")
set(ASCEND_CANN_PACKAGE_PATH "/usr/local/Ascend/ascend-toolkit/latest"
    CACHE STRING "ASCEND CANN package installation directory")
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Debug" CACHE STRING "Build type" FORCE)
endif()
if(CMAKE_INSTALL_PREFIX STREQUAL /usr/local)
    set(CMAKE_INSTALL_PREFIX "${CMAKE_CURRENT_LIST_DIR}/out" CACHE STRING "install" FORCE)
endif()

set(ARITH_OP "reduce32" CACHE STRING "reduce32|caddq|pointwise|decompose|makehint|chknorm|pack_w1")
set(ARITH_IMPL "scalar" CACHE STRING "scalar|vector")
set(ARITH_REPEATS "64" CACHE STRING "repeat count inside kernel (amplify compute)")

set(_ARITH_OP_DEF "")
if("${ARITH_OP}" STREQUAL "reduce32")
  set(_ARITH_OP_DEF "ARITH_OP_REDUCE32")
elseif("${ARITH_OP}" STREQUAL "caddq")
  set(_ARITH_OP_DEF "ARITH_OP_CADDQ")
elseif("${ARITH_OP}" STREQUAL "pointwise")
  set(_ARITH_OP_DEF "ARITH_OP_POINTWISE")
elseif("${ARITH_OP}" STREQUAL "decompose")
  set(_ARITH_OP_DEF "ARITH_OP_DECOMPOSE")
elseif("${ARITH_OP}" STREQUAL "makehint")
  set(_ARITH_OP_DEF "ARITH_OP_MAKEHINT")
elseif("${ARITH_OP}" STREQUAL "chknorm")
  set(_ARITH_OP_DEF "ARITH_OP_CHKNORM")
elseif("${ARITH_OP}" STREQUAL "pack_w1")
  set(_ARITH_OP_DEF "ARITH_OP_PACK_W1")
else()
  message(FATAL_ERROR "ARITH_OP must be reduce32|caddq|pointwise|decompose|makehint|chknorm|pack_w1, got ${ARITH_OP}")
endif()

set(_ARITH_IMPL_DEF "")
if("${ARITH_IMPL}" STREQUAL "scalar")
  set(_ARITH_IMPL_DEF "ARITH_IMPL_SCALAR")
elseif("${ARITH_IMPL}" STREQUAL "vector")
  set(_ARITH_IMPL_DEF "ARITH_IMPL_VECTOR")
else()
  message(FATAL_ERROR "ARITH_IMPL must be scalar|vector, got ${ARITH_IMPL}")
endif()

message(STATUS "ARITH_OP=${ARITH_OP} ARITH_IMPL=${ARITH_IMPL} ARITH_REPEATS=${ARITH_REPEATS}")

# SIM host_bisheng 不吃 ascendc_compile_definitions → 写死配置头，双路径同见。
file(WRITE "${TEST_ROOT}/include/arith_config.hpp"
"#pragma once\n"
"#define ${_ARITH_OP_DEF} 1\n"
"#define ${_ARITH_IMPL_DEF} 1\n"
"#ifndef ARITH_REPEATS\n"
"#define ARITH_REPEATS ${ARITH_REPEATS}\n"
"#endif\n"
)

set(KERNEL_FILES ${TEST_ROOT}/single_aiv_mldsa_arith.cpp)
set(CUSTOM_ASCEND310P_LIST "Ascend310P1" "Ascend310P3")

if("${RUN_MODE}" STREQUAL "cpu")
    include(cmake/cpu_lib.cmake)
elseif("${RUN_MODE}" STREQUAL "sim" OR "${RUN_MODE}" STREQUAL "npu")
    include(cmake/npu_lib.cmake)
else()
    message(FATAL_ERROR "invalid RUN_MODE: ${RUN_MODE}")
endif()

# A/B macros also on device via ascendc_compile_definitions（见 npu_lib）；配置头兜底 host_bisheng。

add_executable(ascendc_kernels_bbit ${TEST_ROOT}/main.cpp)
target_include_directories(ascendc_kernels_bbit PRIVATE ${TEST_ROOT} ${TEST_ROOT}/include)
target_compile_options(ascendc_kernels_bbit PRIVATE
    $<BUILD_INTERFACE:$<$<STREQUAL:${RUN_MODE},cpu>:-g>>
    -O2 -std=c++17 -D_GLIBCXX_USE_CXX11_ABI=0 -Wall)
target_compile_definitions(ascendc_kernels_bbit PRIVATE
    $<$<BOOL:$<IN_LIST:${SOC_VERSION},${CUSTOM_ASCEND310P_LIST}>>:CUSTOM_ASCEND310P>
    $<$<STREQUAL:${RUN_MODE},cpu>:ASCENDC_CPU_DEBUG>
    SOC_VERSION="${SOC_VERSION}")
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
