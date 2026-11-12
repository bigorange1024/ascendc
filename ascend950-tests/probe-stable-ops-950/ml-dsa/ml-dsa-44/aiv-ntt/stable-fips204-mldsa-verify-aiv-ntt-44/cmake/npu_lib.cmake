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
    ${KECCAK_INC}
)

ascendc_compile_definitions(ascendc_kernels_${RUN_MODE} PRIVATE
    $<$<BOOL:$<IN_LIST:${SOC_VERSION},${CUSTOM_ASCEND310P_LIST}>>:CUSTOM_ASCEND310P>
    VERIFY_NTT_AIV=${VERIFY_NTT_AIV_VAL}
    VERIFY_EXP_PW_V2B=${VERIFY_EXP_PW_V2B_VAL}
    VERIFY_EXP_PW_V2A=${VERIFY_EXP_PW_V2A_VAL}
    VERIFY_EXP_PACK_W1=${VERIFY_EXP_PACK_W1_VAL}
    VERIFY_EXP_CHKNORM=${VERIFY_EXP_CHKNORM_VAL}
    VERIFY_EXP_EXPANDA_PRE=${VERIFY_EXP_EXPANDA_PRE_VAL}
)
if(DEFINED S44VFY_PROBE_CUT)
    ascendc_compile_definitions(ascendc_kernels_${RUN_MODE} PRIVATE S44VFY_PROBE_CUT=${S44VFY_PROBE_CUT})
endif()
