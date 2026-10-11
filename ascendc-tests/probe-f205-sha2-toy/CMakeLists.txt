cmake_minimum_required(VERSION 3.16)
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_CXX_STANDARD 17)
project(sha2_toy_probe)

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
if(NOT DEFINED sha2_mode)
  set(sha2_mode "s0")
endif()

set(SMOKE_NAME "sha2_toy")
set(KERNEL_ENTRY "${CMAKE_SOURCE_DIR}/sha2_toy_entry.cpp")
set(SHA2_INC "${CMAKE_SOURCE_DIR}/../../library/shared/sha2_kernel")

set(SIM_LIB_DIR "${install_path}/tools/simulator/${sim_device}/lib")
if(NOT EXISTS "${SIM_LIB_DIR}")
  set(SIM_LIB_DIR "${install_path}/toolkit/tools/simulator/${sim_device}/lib")
endif()

# 编译期模式宏（多个 -D 必须是 list 元素）
set(SHA2_MODE_DEFS "")
set(SHA2_MODE_CCEC_DEFS "")
string(TOLOWER "${sha2_mode}" _mode)
if(_mode STREQUAL "s1")
  list(APPEND SHA2_MODE_DEFS SHA2_MODE_S1)
  list(APPEND SHA2_MODE_CCEC_DEFS "-DSHA2_MODE_S1")
elseif(_mode STREQUAL "s3")
  list(APPEND SHA2_MODE_DEFS SHA2_MODE_S0 SHA256_ROUND_UNROLL4)
  list(APPEND SHA2_MODE_CCEC_DEFS "-DSHA2_MODE_S0" "-DSHA256_ROUND_UNROLL4")
elseif(_mode STREQUAL "s4")
  list(APPEND SHA2_MODE_DEFS SHA2_MODE_S0 SHA256_BE_WIDE)
  list(APPEND SHA2_MODE_CCEC_DEFS "-DSHA2_MODE_S0" "-DSHA256_BE_WIDE")
elseif(_mode STREQUAL "b0")
  list(APPEND SHA2_MODE_DEFS SHA2_MODE_B0)
  list(APPEND SHA2_MODE_CCEC_DEFS "-DSHA2_MODE_B0")
elseif(_mode STREQUAL "mb4")
  list(APPEND SHA2_MODE_DEFS SHA2_MODE_MB4)
  list(APPEND SHA2_MODE_CCEC_DEFS "-DSHA2_MODE_MB4")
elseif(_mode STREQUAL "mb8")
  list(APPEND SHA2_MODE_DEFS SHA2_MODE_MB8)
  list(APPEND SHA2_MODE_CCEC_DEFS "-DSHA2_MODE_MB8")
elseif(_mode STREQUAL "pi")
  list(APPEND SHA2_MODE_DEFS SHA2_MODE_PI)
  list(APPEND SHA2_MODE_CCEC_DEFS "-DSHA2_MODE_PI")
elseif(_mode STREQUAL "aiv")
  list(APPEND SHA2_MODE_DEFS SHA2_MODE_AIV)
  list(APPEND SHA2_MODE_CCEC_DEFS "-DSHA2_MODE_AIV")
elseif(_mode STREQUAL "h512")
  list(APPEND SHA2_MODE_DEFS SHA2_MODE_H512)
  list(APPEND SHA2_MODE_CCEC_DEFS "-DSHA2_MODE_H512")
else()
  list(APPEND SHA2_MODE_DEFS SHA2_MODE_S0)
  list(APPEND SHA2_MODE_CCEC_DEFS "-DSHA2_MODE_S0")
endif()

message(STATUS "probe-f205-sha2-toy mode=${_mode} product=${product_type} run_mode=${run_mode}")

set(ASCENDC_INC_LIST
  "-I${install_path}/include"
  "-I${install_path}/compiler/tikcpp/tikcfw"
  "-I${install_path}/compiler/tikcpp/tikcfw/impl"
  "-I${install_path}/compiler/tikcpp/tikcfw/interface"
  "-I${install_path}/tools/tikicpulib/lib/include"
  "-I${SHA2_INC}"
  "-I${CMAKE_SOURCE_DIR}/auto_gen"
  "-I${CMAKE_SOURCE_DIR}"
)

if(run_mode STREQUAL "cpu")
  if(NOT DEFINED ENV{CMAKE_PREFIX_PATH})
    set(CMAKE_PREFIX_PATH ${install_path}/tools/tikicpulib/lib/cmake)
  endif()
  find_package(tikicpulib REQUIRED)

  add_library(sha2_toy_kernel_cpu SHARED ${KERNEL_ENTRY})
  target_include_directories(sha2_toy_kernel_cpu PRIVATE ${SHA2_INC} ${CMAKE_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}/auto_gen ${install_path}/include)
  target_compile_definitions(sha2_toy_kernel_cpu PRIVATE ASCENDC_CPU_DEBUG ${SHA2_MODE_DEFS})
  target_compile_options(sha2_toy_kernel_cpu PRIVATE -g -O0 -std=c++17)
  target_link_libraries(sha2_toy_kernel_cpu PUBLIC tikicpulib::${product_type})

  add_executable(${SMOKE_NAME}_cpu ${CMAKE_SOURCE_DIR}/main.cpp)
  target_include_directories(${SMOKE_NAME}_cpu PRIVATE ${SHA2_INC} ${CMAKE_SOURCE_DIR}
    ${install_path}/include)
  target_compile_definitions(${SMOKE_NAME}_cpu PRIVATE ASCENDC_CPU_DEBUG ${SHA2_MODE_DEFS})
  target_compile_options(${SMOKE_NAME}_cpu PRIVATE -g -std=c++17)
  target_link_libraries(${SMOKE_NAME}_cpu PRIVATE sha2_toy_kernel_cpu ascendcl tikicpulib::${product_type})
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
      ${SHA2_MODE_CCEC_DEFS}
      "-O2" "-std=c++17" ${CCEC_RUNTIME_OPTS}
      "-L${install_path}/lib64" "-lascendcl" "-lerror_manager" "-lstdc++"
      "--cce-aicore-arch=${ccec_aicore_arch}"
      "-L${install_path}/tools/tikicpulib/lib/${tikicpu_lib_device}"
      "-o" ${CMAKE_SOURCE_DIR}/${SMOKE_NAME}_npu
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
    COMMENT "Building ${SMOKE_NAME}_npu (${run_mode}, ${sha2_mode})"
  )
endif()
