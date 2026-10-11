/**
 * @file sha2_tiling_data.h
 * @brief SHA2 toy 探针 tiling：Host 下发规模，设备回写 reserved2=PASS。
 */
#pragma once

#include <cstdint>

struct Sha2ToyTilingData {
    uint32_t batch;
    uint32_t maxMsgLen;
    uint32_t outLen;
    uint32_t blockDim;
    uint32_t modeTag; /* 调试用，与编译期 SHA2_MODE 一致即可 */
    uint32_t reserved0;
    uint32_t reserved1;
    uint32_t reserved2; /* 1=PASS, 0=FAIL */
};
