if(EXISTS ${ASCEND_CANN_PACKAGE_PATH}/compiler/tikcpp/ascendc_kernel_cmake)
    set(ASCENDC_CMAKE_DIR ${ASCEND_CANN_PACKAGE_PATH}/compiler/tikcpp/ascendc_kernel_cmake)
elseif(EXISTS ${ASCEND_CANN_PACKAGE_PATH}/tools/tikcpp/ascendc_kernel_cmake)
    set(ASCENDC_CMAKE_DIR ${ASCEND_CANN_PACKAGE_PATH}/tools/tikcpp/ascendc_kernel_cmake)
else()
    message(FATAL_ERROR "ascendc_kernel_cmake does not exist ,please check whether the cann package is installed")
endif()
include(${ASCENDC_CMAKE_DIR}/ascendc.cmake)

ascendc_library(ascendc_kernels_${RUN_MODE} SHARED ${KERNEL_FILES})
ascendc_include_directories(ascendc_kernels_${RUN_MODE} PRIVATE ${TEST_ROOT}
    ${TEST_ROOT}/include
    ${TEST_ROOT}/generated
    ${TEST_ROOT}/vf
    ${REPO_ROOT}/library/shared
    ${REPO_ROOT}/library/shared/keccak_f1600_kernel)

ascendc_compile_definitions(ascendc_kernels_${RUN_MODE} PRIVATE
    $<$<BOOL:$<IN_LIST:${SOC_VERSION},${CUSTOM_ASCEND310P_LIST}>>:CUSTOM_ASCEND310P>
)
# B01 相位探针：cmake -DB01_PROBE_CUT=1..5；默认 0=生产路径
if(DEFINED B01_PROBE_CUT)
    ascendc_compile_definitions(ascendc_kernels_${RUN_MODE} PRIVATE B01_PROBE_CUT=${B01_PROBE_CUT})
endif()
if(DEFINED B02_U_CUT)
    ascendc_compile_definitions(ascendc_kernels_${RUN_MODE} PRIVATE B02_U_CUT=${B02_U_CUT})
endif()
if(DEFINED R03_BASEMUL_VF)
    ascendc_compile_definitions(ascendc_kernels_${RUN_MODE} PRIVATE R03_BASEMUL_VF=${R03_BASEMUL_VF})
endif()
if(DEFINED R01_KECCAK_VF)
    ascendc_compile_definitions(ascendc_kernels_${RUN_MODE} PRIVATE R01_KECCAK_VF=${R01_KECCAK_VF})
endif()
if(DEFINED R_U_BASEMUL_VF)
    ascendc_compile_definitions(ascendc_kernels_${RUN_MODE} PRIVATE R_U_BASEMUL_VF=${R_U_BASEMUL_VF})
endif()
