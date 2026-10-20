cmake_minimum_required(VERSION 3.16)
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_CXX_STANDARD 17)
project(slh_hash_batch_probe)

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
  set(ccec_aicore_arch "dav-c220")
endif()
if(NOT DEFINED run_mode)
  set(run_mode "cpu")
endif()
if(NOT DEFINED slh_probe)
  set(slh_probe "bridge")
endif()

set(SMOKE_NAME "slh_hash_batch")
set(SLH_PROBE_DEFS "")
if(slh_probe STREQUAL "wots_leaf0")
  list(APPEND SLH_PROBE_DEFS SLH_PROBE_WOTS)
elseif(slh_probe STREQUAL "fors_leaves")
  list(APPEND SLH_PROBE_DEFS SLH_PROBE_FORS)
elseif(slh_probe STREQUAL "fors_leaves_serial")
  list(APPEND SLH_PROBE_DEFS SLH_PROBE_FORS_SERIAL)
elseif(slh_probe STREQUAL "fors_leaves_oneshot")
  list(APPEND SLH_PROBE_DEFS SLH_PROBE_FORS_ONESHOT)
elseif(slh_probe STREQUAL "bridge_oneshot")
  list(APPEND SLH_PROBE_DEFS SLH_PROBE_BRIDGE_ONESHOT)
elseif(slh_probe STREQUAL "bridge_oneshot_mb")
  list(APPEND SLH_PROBE_DEFS SLH_PROBE_BRIDGE_ONESHOT_MB)
  if(DEFINED ENV{SLH_MB_L} AND NOT "$ENV{SLH_MB_L}" STREQUAL "")
    list(APPEND SLH_PROBE_DEFS "SLH_MB_L=$ENV{SLH_MB_L}")
  else()
    list(APPEND SLH_PROBE_DEFS SLH_MB_L=2)
  endif()
elseif(slh_probe STREQUAL "bridge_oneshot_shard")
  list(APPEND SLH_PROBE_DEFS SLH_PROBE_BRIDGE_ONESHOT_SHARD)
  if(DEFINED ENV{SLH_SHARD_FULL} AND "$ENV{SLH_SHARD_FULL}" STREQUAL "1")
    list(APPEND SLH_PROBE_DEFS SLH_SHARD_FULL)
  endif()
elseif(slh_probe STREQUAL "wots_leaf0_shard")
  list(APPEND SLH_PROBE_DEFS SLH_PROBE_WOTS_SHARD)
elseif(slh_probe STREQUAL "wots_leaf0_shard_pk")
  list(APPEND SLH_PROBE_DEFS SLH_PROBE_WOTS_SHARD_PK)
  # SLH_WOTS_PK_BARRIER=host|none|soft|hard（默认 host=两段 Host launch）
  set(_pk_bar "$ENV{SLH_WOTS_PK_BARRIER}")
  if(_pk_bar STREQUAL "" OR _pk_bar STREQUAL "host")
    list(APPEND SLH_PROBE_DEFS SLH_WOTS_PK_BARRIER_HOST)
  elseif(_pk_bar STREQUAL "none")
    list(APPEND SLH_PROBE_DEFS SLH_WOTS_PK_BARRIER_NONE)
  elseif(_pk_bar STREQUAL "soft")
    list(APPEND SLH_PROBE_DEFS SLH_WOTS_PK_BARRIER_SOFT)
  elseif(_pk_bar STREQUAL "hard")
    list(APPEND SLH_PROBE_DEFS SLH_WOTS_PK_BARRIER_HARD)
  else()
    message(FATAL_ERROR "SLH_WOTS_PK_BARRIER must be host|none|soft|hard (got '${_pk_bar}')")
  endif()
elseif(slh_probe STREQUAL "wots_ht_d_shard")
  list(APPEND SLH_PROBE_DEFS SLH_PROBE_WOTS_HT_D_SHARD)
elseif(slh_probe STREQUAL "wots_xmss_auth_shard")
  list(APPEND SLH_PROBE_DEFS SLH_PROBE_WOTS_XMSS_AUTH_SHARD)
elseif(slh_probe STREQUAL "fors_leaves_shard")
  list(APPEND SLH_PROBE_DEFS SLH_PROBE_FORS_SHARD)
elseif(slh_probe STREQUAL "bridge_process")
  list(APPEND SLH_PROBE_DEFS SLH_PROBE_BRIDGE_PROCESS)
elseif(slh_probe STREQUAL "sign_dispatch")
  list(APPEND SLH_PROBE_DEFS SLH_PROBE_SIGN_DISPATCH)
elseif(slh_probe STREQUAL "sign_dispatch_shard")
  list(APPEND SLH_PROBE_DEFS SLH_PROBE_SIGN_DISPATCH_SHARD)
endif()
message(STATUS "slh_probe=${slh_probe} defs=${SLH_PROBE_DEFS}")
set(REPO_ROOT "${CMAKE_SOURCE_DIR}/../..")
set(KERNEL_ENTRY "${CMAKE_SOURCE_DIR}/slh_hash_batch_entry.cpp")
set(SHAKE_XOF_INC "${CMAKE_SOURCE_DIR}/../../library/shared/shake_xof_kernel")
set(KECCAK_INC "${CMAKE_SOURCE_DIR}/../../library/shared/keccak_f1600_kernel")

set(SIM_LIB_DIR "${install_path}/tools/simulator/${sim_device}/lib")
if(NOT EXISTS "${SIM_LIB_DIR}")
  set(SIM_LIB_DIR "${install_path}/toolkit/tools/simulator/${sim_device}/lib")
endif()

message(STATUS "probe-f205-slhdsa-shake-hash-batch product=${product_type} run_mode=${run_mode} sim_lib=${SIM_LIB_DIR}")

set(ASCENDC_INC_LIST
  "-I${install_path}/include"
  "-I${install_path}/compiler/tikcpp/tikcfw"
  "-I${install_path}/compiler/tikcpp/tikcfw/impl"
  "-I${install_path}/compiler/tikcpp/tikcfw/interface"
  "-I${install_path}/tools/tikicpulib/lib/include"
  "-I${SHAKE_XOF_INC}"
  "-I${KECCAK_INC}"
  "-I${CMAKE_SOURCE_DIR}/auto_gen"
  "-I${CMAKE_SOURCE_DIR}"
)

if(run_mode STREQUAL "cpu")
  if(NOT DEFINED ENV{CMAKE_PREFIX_PATH})
    set(CMAKE_PREFIX_PATH ${install_path}/tools/tikicpulib/lib/cmake)
  endif()
  find_package(tikicpulib REQUIRED)

  add_library(slh_hash_batch_kernel_cpu SHARED ${KERNEL_ENTRY})
  target_include_directories(slh_hash_batch_kernel_cpu PRIVATE ${SHAKE_XOF_INC} ${KECCAK_INC} ${CMAKE_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}/auto_gen ${install_path}/include)
  target_compile_definitions(slh_hash_batch_kernel_cpu PRIVATE ASCENDC_CPU_DEBUG ${SLH_PROBE_DEFS})
  target_compile_options(slh_hash_batch_kernel_cpu PRIVATE -g -O0 -std=c++17)
  target_link_libraries(slh_hash_batch_kernel_cpu PUBLIC tikicpulib::${product_type})

  add_executable(${SMOKE_NAME}_cpu ${CMAKE_SOURCE_DIR}/main.cpp)
  target_include_directories(${SMOKE_NAME}_cpu PRIVATE ${SHAKE_XOF_INC} ${KECCAK_INC} ${CMAKE_SOURCE_DIR}
    ${install_path}/include)
  target_compile_definitions(${SMOKE_NAME}_cpu PRIVATE ASCENDC_CPU_DEBUG ${SLH_PROBE_DEFS})
  target_compile_options(${SMOKE_NAME}_cpu PRIVATE -g -std=c++17)
  target_link_libraries(${SMOKE_NAME}_cpu PRIVATE slh_hash_batch_kernel_cpu ascendcl tikicpulib::${product_type})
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

  # 注意：多个 -D 必须是 CMake list 元素，不能写进同一带空格字符串（否则 ccec 只吃到一个 argv）
  set(SLH_PROBE_CCEC_DEFS "")
  if(slh_probe STREQUAL "wots_leaf0")
    list(APPEND SLH_PROBE_CCEC_DEFS "-DSLH_PROBE_WOTS")
  elseif(slh_probe STREQUAL "fors_leaves")
    list(APPEND SLH_PROBE_CCEC_DEFS "-DSLH_PROBE_FORS")
  elseif(slh_probe STREQUAL "fors_leaves_serial")
    list(APPEND SLH_PROBE_CCEC_DEFS "-DSLH_PROBE_FORS_SERIAL")
  elseif(slh_probe STREQUAL "fors_leaves_oneshot")
    list(APPEND SLH_PROBE_CCEC_DEFS "-DSLH_PROBE_FORS_ONESHOT")
  elseif(slh_probe STREQUAL "bridge_oneshot")
    list(APPEND SLH_PROBE_CCEC_DEFS "-DSLH_PROBE_BRIDGE_ONESHOT")
  elseif(slh_probe STREQUAL "bridge_oneshot_mb")
    list(APPEND SLH_PROBE_CCEC_DEFS "-DSLH_PROBE_BRIDGE_ONESHOT_MB")
    if(DEFINED ENV{SLH_MB_L} AND NOT "$ENV{SLH_MB_L}" STREQUAL "")
      list(APPEND SLH_PROBE_CCEC_DEFS "-DSLH_MB_L=$ENV{SLH_MB_L}")
    else()
      list(APPEND SLH_PROBE_CCEC_DEFS "-DSLH_MB_L=2")
    endif()
  elseif(slh_probe STREQUAL "bridge_oneshot_shard")
    list(APPEND SLH_PROBE_CCEC_DEFS "-DSLH_PROBE_BRIDGE_ONESHOT_SHARD")
    if(DEFINED ENV{SLH_SHARD_FULL} AND "$ENV{SLH_SHARD_FULL}" STREQUAL "1")
      list(APPEND SLH_PROBE_CCEC_DEFS "-DSLH_SHARD_FULL")
    endif()
  elseif(slh_probe STREQUAL "wots_leaf0_shard")
    list(APPEND SLH_PROBE_CCEC_DEFS "-DSLH_PROBE_WOTS_SHARD")
  elseif(slh_probe STREQUAL "wots_leaf0_shard_pk")
    list(APPEND SLH_PROBE_CCEC_DEFS "-DSLH_PROBE_WOTS_SHARD_PK")
    # NPU/SIM 走 ccec：barrier 宏必须进 SLH_PROBE_CCEC_DEFS（CPU 的 SLH_PROBE_DEFS 不够）
    set(_pk_bar_ccec "$ENV{SLH_WOTS_PK_BARRIER}")
    if(_pk_bar_ccec STREQUAL "" OR _pk_bar_ccec STREQUAL "host")
      list(APPEND SLH_PROBE_CCEC_DEFS "-DSLH_WOTS_PK_BARRIER_HOST")
    elseif(_pk_bar_ccec STREQUAL "none")
      list(APPEND SLH_PROBE_CCEC_DEFS "-DSLH_WOTS_PK_BARRIER_NONE")
    elseif(_pk_bar_ccec STREQUAL "soft")
      list(APPEND SLH_PROBE_CCEC_DEFS "-DSLH_WOTS_PK_BARRIER_SOFT")
    elseif(_pk_bar_ccec STREQUAL "hard")
      list(APPEND SLH_PROBE_CCEC_DEFS "-DSLH_WOTS_PK_BARRIER_HARD")
    else()
      message(FATAL_ERROR "SLH_WOTS_PK_BARRIER must be host|none|soft|hard (got '${_pk_bar_ccec}')")
    endif()
  elseif(slh_probe STREQUAL "wots_ht_d_shard")
    list(APPEND SLH_PROBE_CCEC_DEFS "-DSLH_PROBE_WOTS_HT_D_SHARD")
  elseif(slh_probe STREQUAL "wots_xmss_auth_shard")
    list(APPEND SLH_PROBE_CCEC_DEFS "-DSLH_PROBE_WOTS_XMSS_AUTH_SHARD")
  elseif(slh_probe STREQUAL "fors_leaves_shard")
    list(APPEND SLH_PROBE_CCEC_DEFS "-DSLH_PROBE_FORS_SHARD")
  elseif(slh_probe STREQUAL "bridge_process")
    list(APPEND SLH_PROBE_CCEC_DEFS "-DSLH_PROBE_BRIDGE_PROCESS")
  elseif(slh_probe STREQUAL "sign_dispatch")
    list(APPEND SLH_PROBE_CCEC_DEFS "-DSLH_PROBE_SIGN_DISPATCH")
  elseif(slh_probe STREQUAL "sign_dispatch_shard")
    list(APPEND SLH_PROBE_CCEC_DEFS "-DSLH_PROBE_SIGN_DISPATCH_SHARD")
  endif()

  add_custom_target(${SMOKE_NAME}_npu ALL
    COMMAND ccec -x cce ${KERNEL_ENTRY} -x c++ ${CMAKE_SOURCE_DIR}/main.cpp
      ${ASCENDC_INC_LIST}
      ${SLH_PROBE_CCEC_DEFS}
      "-O2" "-std=c++17" ${CCEC_RUNTIME_OPTS}
      "-L${install_path}/lib64" "-lascendcl" "-lerror_manager" "-lstdc++"
      "--cce-aicore-arch=${ccec_aicore_arch}"
      "-L${install_path}/tools/tikicpulib/lib/${tikicpu_lib_device}"
      "-o" ${CMAKE_SOURCE_DIR}/${SMOKE_NAME}_npu
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
    COMMENT "Building ${SMOKE_NAME}_npu (${run_mode}, ${slh_probe})"
  )
endif()
