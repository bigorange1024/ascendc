if(EXISTS ${ASCEND_CANN_PACKAGE_PATH}/compiler/tikcpp/ascendc_kernel_cmake)
    set(ASCENDC_CMAKE_DIR ${ASCEND_CANN_PACKAGE_PATH}/compiler/tikcpp/ascendc_kernel_cmake)
elseif(EXISTS ${ASCEND_CANN_PACKAGE_PATH}/tools/tikcpp/ascendc_kernel_cmake)
    set(ASCENDC_CMAKE_DIR ${ASCEND_CANN_PACKAGE_PATH}/tools/tikcpp/ascendc_kernel_cmake)
else()
    message(FATAL_ERROR "ascendc_kernel_cmake does not exist ,please check whether the cann package is installed")
endif()
include(${ASCENDC_CMAKE_DIR}/ascendc.cmake)

if(NOT DEFINED VER_FUSE_DIAG)
    set(VER_FUSE_DIAG 0)
endif()

ascendc_library(ascendc_kernels_${RUN_MODE} SHARED ${KERNEL_FILES})
ascendc_include_directories(ascendc_kernels_${RUN_MODE} PRIVATE
    ${TEST_ROOT}
    ${TEST_ROOT}/vendor/cube_ntt
    ${TEST_ROOT}/include
    ${KECCAK_INC})

ascendc_compile_definitions(ascendc_kernels_${RUN_MODE} PRIVATE
    $<$<BOOL:$<IN_LIST:${SOC_VERSION},${CUSTOM_ASCEND310P_LIST}>>:CUSTOM_ASCEND310P>
    VER_FUSE_DIAG=${VER_FUSE_DIAG}
)

# bisheng MainScalar stack 仅 16/32KiB。Cube 墙必须 inline（noinline 墙 SIM 挂死，
# 与 --cce-auto-sync 无关）。全量多处 inline 墙曾 33832>32768 → fuse 内单调用点相位机。
