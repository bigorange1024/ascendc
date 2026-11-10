# EN06：SIM/NPU 设备侧库；含 shake/keccak shared；本刀禁 -r npu。
if(EXISTS ${ASCEND_CANN_PACKAGE_PATH}/compiler/tikcpp/ascendc_kernel_cmake)
    set(ASCENDC_CMAKE_DIR ${ASCEND_CANN_PACKAGE_PATH}/compiler/tikcpp/ascendc_kernel_cmake)
elseif(EXISTS ${ASCEND_CANN_PACKAGE_PATH}/tools/tikcpp/ascendc_kernel_cmake)
    set(ASCENDC_CMAKE_DIR ${ASCEND_CANN_PACKAGE_PATH}/tools/tikcpp/ascendc_kernel_cmake)
else()
    message(FATAL_ERROR "ascendc_kernel_cmake does not exist ,please check whether the cann package is installed")
endif()
include(${ASCENDC_CMAKE_DIR}/ascendc.cmake)

ascendc_library(ascendc_kernels_${RUN_MODE} SHARED ${KERNEL_FILES})
ascendc_include_directories(ascendc_kernels_${RUN_MODE} PRIVATE
    ${TEST_ROOT}
    ${SHARED_ROOT}
    ${SHAKE_INC}
    ${KECCAK_INC}
)

ascendc_compile_definitions(ascendc_kernels_${RUN_MODE} PRIVATE
    $<$<BOOL:$<IN_LIST:${SOC_VERSION},${CUSTOM_ASCEND310P_LIST}>>:CUSTOM_ASCEND310P>
)
if(DEFINED C_E768_PROBE_CUT)
    ascendc_compile_definitions(ascendc_kernels_${RUN_MODE} PRIVATE C_E768_PROBE_CUT=${C_E768_PROBE_CUT})
endif()
if(DEFINED C_E768_H_SAMPLE_NTT_BATCH)
    ascendc_compile_definitions(ascendc_kernels_${RUN_MODE} PRIVATE C_E768_H_SAMPLE_NTT_BATCH=${C_E768_H_SAMPLE_NTT_BATCH})
endif()
if(DEFINED C_E768_H_DUAL_AIV_SAMPLE_NTT)
    ascendc_compile_definitions(ascendc_kernels_${RUN_MODE} PRIVATE C_E768_H_DUAL_AIV_SAMPLE_NTT=${C_E768_H_DUAL_AIV_SAMPLE_NTT})
endif()
