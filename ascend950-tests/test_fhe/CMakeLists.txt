cmake_minimum_required(VERSION 3.16)
project(fhe_negacyclic_ntt_950)

set(RUN_MODE "npu" CACHE STRING "本用例只接受 npu")
set(SOC_VERSION "Ascend950PR_9599" CACHE STRING "system on chip type")
set(ASCEND_CANN_PACKAGE_PATH "/usr/local/Ascend/cann-9.1.0"
    CACHE STRING "CANN 9.1 安装目录")
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Release" CACHE STRING "Build type" FORCE)
endif()
if(CMAKE_INSTALL_PREFIX STREQUAL /usr/local)
    set(CMAKE_INSTALL_PREFIX "${CMAKE_CURRENT_LIST_DIR}/out" CACHE STRING "install prefix" FORCE)
endif()
if(NOT "${RUN_MODE}" STREQUAL "npu")
    message(FATAL_ERROR "test_fhe 的 NTT 只在 950 npu 上对拍，当前 RUN_MODE=${RUN_MODE}")
endif()

set(KERNEL_FILES ${CMAKE_CURRENT_SOURCE_DIR}/src/fhe_negacyclic_ntt.cpp)
include(cmake/npu_lib.cmake)

add_executable(fhe_ntt_host ${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp)
target_include_directories(fhe_ntt_host PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_BINARY_DIR})
target_compile_options(fhe_ntt_host PRIVATE -O2 -std=c++17 -Wall -Wextra -Werror)
target_compile_definitions(fhe_ntt_host PRIVATE SOC_VERSION="${SOC_VERSION}")
target_link_libraries(fhe_ntt_host PRIVATE
    host_intf_pub
    ascendc_kernels_${RUN_MODE}
    tiling_api
    register
    platform
    ascendalog
    unified_dlog
    dl)

install(TARGETS fhe_ntt_host RUNTIME DESTINATION bin)
