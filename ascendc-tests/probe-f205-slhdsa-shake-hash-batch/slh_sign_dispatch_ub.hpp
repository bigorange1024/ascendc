/**
 * @file slh_sign_dispatch_ub.hpp
 * @brief E5 预备：同核挂 WOTS leaf0 批 + FORS 叶子批（非完整 SignInternal）。
 */
#pragma once

#include "slh_fors_batch_ub.hpp"
#include "slh_wots_batch_ub.hpp"

namespace SpitSignDispatch {

__aicore__ inline uint32_t RunDispatchUb()
{
    const uint32_t wots_ok = SlhWotsBatch::RunLeaf0Ub();
    if (wots_ok == 0U) {
        return 0U;
    }
    const uint32_t fors_ok = SlhForsBatch::RunForsLeavesUb();
    if (fors_ok == 0U) {
        return 0U;
    }
    return 1U;
}

}  // namespace SpitSignDispatch
