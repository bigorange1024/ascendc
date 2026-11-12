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
    ${TEST_ROOT}/include
    ${TEST_ROOT}/vf
    ${KECCAK_INC}
)

ascendc_compile_definitions(ascendc_kernels_${RUN_MODE} PRIVATE
    $<$<BOOL:$<IN_LIST:${SOC_VERSION},${CUSTOM_ASCEND310P_LIST}>>:CUSTOM_ASCEND310P>
    SIGN_NTT_AIV=${SIGN_NTT_AIV_VAL}
)
if(DEFINED S65_PROBE_CUT)
    ascendc_compile_definitions(ascendc_kernels_${RUN_MODE} PRIVATE S65_PROBE_CUT=${S65_PROBE_CUT})
endif()
if(DEFINED S65_R_U_POINTWISE_VF)
    ascendc_compile_definitions(ascendc_kernels_${RUN_MODE} PRIVATE S65_R_U_POINTWISE_VF=${S65_R_U_POINTWISE_VF})
endif()
if(DEFINED S65_R_UB_EXPAND_VF)
    ascendc_compile_definitions(ascendc_kernels_${RUN_MODE} PRIVATE S65_R_UB_EXPAND_VF=${S65_R_UB_EXPAND_VF})
endif()
if(DEFINED S65_A_CACHE)
    ascendc_compile_definitions(ascendc_kernels_${RUN_MODE} PRIVATE S65_A_CACHE=${S65_A_CACHE})
endif()
