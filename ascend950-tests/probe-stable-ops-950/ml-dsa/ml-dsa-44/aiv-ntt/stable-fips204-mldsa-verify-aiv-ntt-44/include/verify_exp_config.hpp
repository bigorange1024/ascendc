/**
 * @file verify_exp_config.hpp
 * @brief Verify 单核 SIM 优化矩阵开关（由 CMake VERIFY_EXP 注入）。
 *
 * baseline：Gather + UseHint fuse（E2）
 * pw_v2b / pw_v2a / pack_w1 / chknorm / expanda_pre：单因子 A/B
 * combo：合成 ADOPT 子集（实验结案后设）
 */
#pragma once

#ifndef VERIFY_EXP_PW_V2B
#define VERIFY_EXP_PW_V2B 0
#endif
#ifndef VERIFY_EXP_PW_V2A
#define VERIFY_EXP_PW_V2A 0
#endif
#ifndef VERIFY_EXP_PACK_W1
#define VERIFY_EXP_PACK_W1 0
#endif
#ifndef VERIFY_EXP_CHKNORM
#define VERIFY_EXP_CHKNORM 0
#endif
#ifndef VERIFY_EXP_EXPANDA_PRE
#define VERIFY_EXP_EXPANDA_PRE 0
#endif
