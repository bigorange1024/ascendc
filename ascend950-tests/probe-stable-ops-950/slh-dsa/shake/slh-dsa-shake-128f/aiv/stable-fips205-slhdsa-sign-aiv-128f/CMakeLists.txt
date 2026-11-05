cmake_minimum_required(VERSION 3.16)
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_CXX_STANDARD 17)
project(probe_f205_slhdsa_shake_device)

if(NOT DEFINED install_path)
  set(install_path "$ENV{CANN_HOME}")
endif()
if(NOT install_path)
  message(FATAL_ERROR "Set CANN_HOME or pass -Dinstall_path=...")
endif()

if(NOT DEFINED product_type)
  set(product_type "Ascend910B4")
endif()
if(NOT DEFINED sim_device)
  set(sim_device "Ascend910B4")
endif()
if(NOT DEFINED tikicpu_lib_device)
  set(tikicpu_lib_device "${sim_device}")
endif()
if(NOT DEFINED ccec_aicore_arch)
  set(ccec_aicore_arch "dav-c310-vec")
endif()
if(NOT DEFINED run_mode)
  set(run_mode "cpu")
endif()
# 最优 SIM 路径 = 栈上 OneShot；ProcessInline 批默认关（见最优路径实验）
if(NOT DEFINED slh_fors_prf_batch)
  set(slh_fors_prf_batch "OFF")
endif()
if(NOT DEFINED slh_wots_pk_batch)
  set(slh_wots_pk_batch "OFF")
endif()
if(NOT DEFINED slh_wots_leaf_shard)
  set(slh_wots_leaf_shard "OFF")
endif()
if(NOT DEFINED slh_xmss_auth_shard)
  set(slh_xmss_auth_shard "OFF")
endif()
if(NOT DEFINED slh_xmss_auth_selfcheck)
  set(slh_xmss_auth_selfcheck "ON")
endif()
if(NOT DEFINED slh_sign_auth_shard)
  set(slh_sign_auth_shard "OFF")
endif()

set(SMOKE_NAME "slhdsa_shake")
set(REPO_ROOT "${CMAKE_SOURCE_DIR}/../../../../../../..")
set(F205_SHARED_INC "${REPO_ROOT}/library/shared")
set(F205_INTERNAL_OP 2)  # directory-pinned operator
set(KERNEL_ENTRY "${CMAKE_SOURCE_DIR}/aiv_slh_keygen.cpp")
set(KECCAK_INC "${REPO_ROOT}/library/shared/keccak_f1600_kernel")
set(SHAKE_XOF_INC "${REPO_ROOT}/library/shared/shake_xof_kernel")

set(SIM_LIB_DIR "${install_path}/tools/simulator/${sim_device}/lib")
if(NOT EXISTS "${SIM_LIB_DIR}")
  set(SIM_LIB_DIR "${install_path}/toolkit/tools/simulator/${sim_device}/lib")
endif()

set(SLH_BATCH_DEFS "")
set(SLH_BATCH_CCEC_DEFS "")
if(slh_fors_prf_batch STREQUAL "ON" OR slh_fors_prf_batch STREQUAL "1" OR slh_fors_prf_batch STREQUAL "on")
  list(APPEND SLH_BATCH_DEFS SLH_FORS_PRF_BATCH)
  list(APPEND SLH_BATCH_CCEC_DEFS "-DSLH_FORS_PRF_BATCH")
endif()
if(slh_wots_pk_batch STREQUAL "ON" OR slh_wots_pk_batch STREQUAL "1" OR slh_wots_pk_batch STREQUAL "on")
  list(APPEND SLH_BATCH_DEFS SLH_WOTS_PK_BATCH)
  list(APPEND SLH_BATCH_CCEC_DEFS "-DSLH_WOTS_PK_BATCH")
endif()
if(slh_wots_leaf_shard STREQUAL "ON" OR slh_wots_leaf_shard STREQUAL "1" OR slh_wots_leaf_shard STREQUAL "on")
  list(APPEND SLH_BATCH_DEFS SLH_WOTS_LEAF_SHARD)
  list(APPEND SLH_BATCH_CCEC_DEFS "-DSLH_WOTS_LEAF_SHARD")
endif()
if(slh_xmss_auth_shard STREQUAL "ON" OR slh_xmss_auth_shard STREQUAL "1" OR slh_xmss_auth_shard STREQUAL "on")
  list(APPEND SLH_BATCH_DEFS SLH_XMSS_AUTH_SHARD)
  list(APPEND SLH_BATCH_CCEC_DEFS "-DSLH_XMSS_AUTH_SHARD")
  # Host 两段 launch / slot0 共享与 leaf shard 同构
  list(APPEND SLH_BATCH_DEFS SLH_WOTS_LEAF_SHARD)
  list(APPEND SLH_BATCH_CCEC_DEFS "-DSLH_WOTS_LEAF_SHARD")
endif()
if(slh_xmss_auth_selfcheck STREQUAL "ON" OR slh_xmss_auth_selfcheck STREQUAL "1" OR slh_xmss_auth_selfcheck STREQUAL "on")
  list(APPEND SLH_BATCH_DEFS SLH_XMSS_AUTH_SELFCHECK)
  list(APPEND SLH_BATCH_CCEC_DEFS "-DSLH_XMSS_AUTH_SELFCHECK")
endif()
if(slh_sign_auth_shard STREQUAL "ON" OR slh_sign_auth_shard STREQUAL "1" OR slh_sign_auth_shard STREQUAL "on")
  list(APPEND SLH_BATCH_DEFS SLH_SIGN_AUTH_SHARD)
  list(APPEND SLH_BATCH_CCEC_DEFS "-DSLH_SIGN_AUTH_SHARD")
endif()
message(STATUS "slhdsa-shake-device product=${product_type} run_mode=${run_mode} fors_prf=${slh_fors_prf_batch} wots_pk=${slh_wots_pk_batch} wots_leaf_shard=${slh_wots_leaf_shard} xmss_auth_shard=${slh_xmss_auth_shard} auth_selfcheck=${slh_xmss_auth_selfcheck} sign_auth_shard=${slh_sign_auth_shard}")

set(ASCENDC_INC_LIST
  "-I${install_path}/include"
  "-I${install_path}/compiler/tikcpp/tikcfw"
  "-I${install_path}/compiler/tikcpp/tikcfw/impl"
  "-I${install_path}/compiler/tikcpp/tikcfw/interface"
  "-I${install_path}/tools/tikicpulib/lib/include"
  "-I${SHAKE_XOF_INC}"
  "-I${KECCAK_INC}"
  "-I${CMAKE_SOURCE_DIR}/include"
  "-I${CMAKE_SOURCE_DIR}"
  "-I${F205_SHARED_INC}"
  "-DF205_INTERNAL_OP=${F205_INTERNAL_OP}"
)

if(run_mode STREQUAL "cpu")
  if(NOT DEFINED ENV{CMAKE_PREFIX_PATH})
    set(CMAKE_PREFIX_PATH ${install_path}/tools/tikicpulib/lib/cmake)
  endif()
  find_package(tikicpulib REQUIRED)

  add_library(slhdsa_keygen_kernel_cpu SHARED ${KERNEL_ENTRY})
  target_include_directories(slhdsa_keygen_kernel_cpu PRIVATE
    ${F205_SHARED_INC} ${SHAKE_XOF_INC} ${KECCAK_INC} ${CMAKE_SOURCE_DIR}/include ${CMAKE_SOURCE_DIR} ${install_path}/include)
  target_compile_definitions(slhdsa_keygen_kernel_cpu PRIVATE ASCENDC_CPU_DEBUG F205_INTERNAL_OP=${F205_INTERNAL_OP} ${SLH_BATCH_DEFS})
  target_compile_options(slhdsa_keygen_kernel_cpu PRIVATE -g -O2 -std=c++17)
  target_link_libraries(slhdsa_keygen_kernel_cpu PUBLIC tikicpulib::${product_type})

  add_executable(${SMOKE_NAME}_cpu ${CMAKE_SOURCE_DIR}/main.cpp)
  target_include_directories(${SMOKE_NAME}_cpu PRIVATE
    ${F205_SHARED_INC} ${SHAKE_XOF_INC} ${KECCAK_INC} ${CMAKE_SOURCE_DIR}/include ${CMAKE_SOURCE_DIR} ${install_path}/include)
  target_compile_definitions(${SMOKE_NAME}_cpu PRIVATE ASCENDC_CPU_DEBUG F205_INTERNAL_OP=${F205_INTERNAL_OP} ${SLH_BATCH_DEFS})
  target_compile_options(${SMOKE_NAME}_cpu PRIVATE -g -std=c++17)
  target_link_libraries(${SMOKE_NAME}_cpu PRIVATE slhdsa_keygen_kernel_cpu ascendcl tikicpulib::${product_type})
  set_target_properties(${SMOKE_NAME}_cpu PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR})
else()
  if(run_mode STREQUAL "sim")
    set(CCEC_RUNTIME_OPTS
      "-L${SIM_LIB_DIR}"
      "-lruntime_camodel" "-lnpu_drv_camodel" "-lpem_davinci"
      "-Wl,-rpath,${SIM_LIB_DIR}"
    )
  else()
    set(CCEC_RUNTIME_OPTS
      "-L${install_path}/lib64" "-lruntime" "-Wl,-rpath,${install_path}/lib64"
    )
  endif()

  add_custom_target(${SMOKE_NAME}_npu ALL
    COMMAND ccec -x cce ${KERNEL_ENTRY} -x c++ ${CMAKE_SOURCE_DIR}/main.cpp
      ${ASCENDC_INC_LIST}
      ${SLH_BATCH_CCEC_DEFS}
      "-O2" "-std=c++17" ${CCEC_RUNTIME_OPTS}
      "-L${install_path}/lib64" "-lascendcl" "-lerror_manager" "-lstdc++"
      "--cce-aicore-arch=${ccec_aicore_arch}" "-D__DAV_C310__" "-mllvm" "-cce-aicore-stack-size=0x8000" "-mllvm" "-cce-aicore-function-stack-size=0x8000"
      "-L${install_path}/tools/tikicpulib/lib/${tikicpu_lib_device}"
      "-o" ${CMAKE_SOURCE_DIR}/${SMOKE_NAME}_npu
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
    COMMENT "Building ${SMOKE_NAME}_npu (${run_mode}, fors=${slh_fors_prf_batch} wots=${slh_wots_pk_batch} sign_auth=${slh_sign_auth_shard})"
  )
endif()
