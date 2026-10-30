if(NOT DEFINED ENV{CMAKE_PREFIX_PATH})
    set(CMAKE_PREFIX_PATH ${ASCEND_CANN_PACKAGE_PATH}/tools/tikicpulib/lib/cmake)
endif()
find_package(tikicpulib REQUIRED)

add_library(ascendc_kernels_${RUN_MODE} SHARED ${KERNEL_FILES})
target_include_directories(ascendc_kernels_${RUN_MODE} PRIVATE
    ${TEST_ROOT}
    ${TEST_ROOT}/include
    ${KECCAK_INC}
)
target_link_libraries(ascendc_kernels_${RUN_MODE} PUBLIC tikicpulib::${SOC_VERSION})
target_compile_definitions(ascendc_kernels_${RUN_MODE} PRIVATE
    $<$<BOOL:$<IN_LIST:${SOC_VERSION},${CUSTOM_ASCEND310P_LIST}>>:CUSTOM_ASCEND310P>
    $<$<STREQUAL:${RUN_MODE},cpu>:ASCENDC_CPU_DEBUG>
    VERIFY_NTT_AIV=${VERIFY_NTT_AIV_VAL}
    VERIFY_EXP_PW_V2B=${VERIFY_EXP_PW_V2B_VAL}
    VERIFY_EXP_PW_V2A=${VERIFY_EXP_PW_V2A_VAL}
    VERIFY_EXP_PACK_W1=${VERIFY_EXP_PACK_W1_VAL}
    VERIFY_EXP_CHKNORM=${VERIFY_EXP_CHKNORM_VAL}
    VERIFY_EXP_EXPANDA_PRE=${VERIFY_EXP_EXPANDA_PRE_VAL}
)
target_compile_options(ascendc_kernels_${RUN_MODE} PRIVATE -g -O0 -std=c++17)
install(TARGETS ascendc_kernels_${RUN_MODE} DESTINATION ${CMAKE_INSTALL_LIBDIR})
