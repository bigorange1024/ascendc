cmake_minimum_required(VERSION 3.16)
project(Ascend_c)

# incubating exp → repo root five levels up; only library/shared compile deps
set(TEST_ROOT "${CMAKE_CURRENT_LIST_DIR}")
set(REPO_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../../../../..")

set(RUN_MODE "npu" CACHE STRING "cpu/sim/npu")
set(SOC_VERSION "Ascend950PR_9599" CACHE STRING "system on chip type")
set(B01_PROBE_CUT "0" CACHE STRING "B01 early-exit probe cut 0=full 1..5=phase")
set(B02_U_CUT "0" CACHE STRING "B02 û subsegment cut 0=off 1..4=warmup/basemul/inv/pack")
set(R03_BASEMUL_VF "0" CACHE STRING "R03 basemul VF bypass 0=scalar 1=VF")
set(R01_KECCAK_VF "0" CACHE STRING "R01 SampleNTT Shake128 VF 0=off 1=on")
set(R_U_BASEMUL_VF "1" CACHE STRING "R-u Barrett packed basemul VF 0=off 1=on (B02/R-u PASS default on)")
set(ASCEND_CANN_PACKAGE_PATH "/usr/local/Ascend/ascend-toolkit/latest"
    CACHE STRING "ASCEND CANN package installation directory"
)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Debug" CACHE STRING "Build type Release/Debug (default Debug)" FORCE)
endif()
if(CMAKE_INSTALL_PREFIX STREQUAL /usr/local)
    set(CMAKE_INSTALL_PREFIX "${CMAKE_CURRENT_LIST_DIR}/out" CACHE STRING "path for install()" FORCE)
endif()

set(KERNEL_FILES ${TEST_ROOT}/aiv_encaps.cpp ${TEST_ROOT}/r01_keccak_micro.cpp)
set(CUSTOM_ASCEND310P_LIST "Ascend310P1" "Ascend310P3")

if("${RUN_MODE}" STREQUAL "cpu")
    include(cmake/cpu_lib.cmake)
elseif("${RUN_MODE}" STREQUAL "sim" OR "${RUN_MODE}" STREQUAL "npu")
    include(cmake/npu_lib.cmake)
else()
    message(FATAL_ERROR "invalid RUN_MODE: ${RUN_MODE}")
endif()

add_executable(ascendc_kernels_bbit ${TEST_ROOT}/main.cpp)

target_include_directories(ascendc_kernels_bbit PRIVATE ${TEST_ROOT}
    ${TEST_ROOT}/generated
    ${REPO_ROOT}/library/shared
    ${REPO_ROOT}/library/shared/keccak_f1600_kernel)

target_compile_options(ascendc_kernels_bbit PRIVATE
    $<BUILD_INTERFACE:$<$<STREQUAL:${RUN_MODE},cpu>:-g>>
    -O2 -std=c++17 -D_GLIBCXX_USE_CXX11_ABI=0 -Wall -Werror
)

target_compile_definitions(ascendc_kernels_bbit PRIVATE
    $<$<BOOL:$<IN_LIST:${SOC_VERSION},${CUSTOM_ASCEND310P_LIST}>>:CUSTOM_ASCEND310P>
    $<$<STREQUAL:${RUN_MODE},cpu>:ASCENDC_CPU_DEBUG>
    SOC_VERSION="${SOC_VERSION}"
)

target_link_libraries(ascendc_kernels_bbit PRIVATE
    $<BUILD_INTERFACE:$<$<OR:$<STREQUAL:${RUN_MODE},npu>,$<STREQUAL:${RUN_MODE},sim>>:host_intf_pub>>
    $<BUILD_INTERFACE:$<$<STREQUAL:${RUN_MODE},cpu>:ascendcl>>
    ascendc_kernels_${RUN_MODE}
    tiling_api
    register
    platform
    ascendalog
    unified_dlog
    dl
)

if("${RUN_MODE}" STREQUAL "sim")
    set(_ASCENDC_SIM_LIB "${ASCEND_CANN_PACKAGE_PATH}/tools/simulator/${SOC_VERSION}/lib")
    target_link_directories(ascendc_kernels_bbit PRIVATE ${_ASCENDC_SIM_LIB})
    target_link_options(ascendc_kernels_bbit PRIVATE
        "-Wl,-rpath-link,${_ASCENDC_SIM_LIB}"
        "-Wl,-rpath,${_ASCENDC_SIM_LIB}"
    )
endif()

install(TARGETS ascendc_kernels_bbit
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

# R01 Keccak 微基准 host（与 encaps 共用 ascendc_kernels_npu.so）
add_executable(r01_keccak_micro_host ${TEST_ROOT}/r01_micro_main.cpp)
target_include_directories(r01_keccak_micro_host PRIVATE ${TEST_ROOT}
    ${TEST_ROOT}/generated
    ${TEST_ROOT}/out/include/ascendc_kernels_npu
    ${REPO_ROOT}/library/shared
    ${REPO_ROOT}/library/shared/keccak_f1600_kernel)
target_compile_options(r01_keccak_micro_host PRIVATE -O2 -std=c++17 -D_GLIBCXX_USE_CXX11_ABI=0 -Wall -Werror)
target_link_libraries(r01_keccak_micro_host PRIVATE
    $<BUILD_INTERFACE:$<$<OR:$<STREQUAL:${RUN_MODE},npu>,$<STREQUAL:${RUN_MODE},sim>>:host_intf_pub>>
    ascendc_kernels_${RUN_MODE}
    ascendcl
    dl
)
add_dependencies(r01_keccak_micro_host ascendc_kernels_${RUN_MODE})
install(TARGETS r01_keccak_micro_host RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
