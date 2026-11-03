/**
 * AscendC 自动/预置 launch 头：aclrtlaunch_pqc_secure_zero.h。
 * Host 通过 aclrtlaunch_* 启动对应设备入口；勿手改生成语义。
 */
#pragma once
#include "acl/acl_base.h"
#ifndef ACLRT_LAUNCH_KERNEL
#define ACLRT_LAUNCH_KERNEL(kernel_func) aclrtlaunch_##kernel_func
#endif
extern "C" uint32_t aclrtlaunch_pqc_secure_zero(uint32_t, aclrtStream, void*, uint64_t);
