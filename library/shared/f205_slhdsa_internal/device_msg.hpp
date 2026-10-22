/**
 * @file device_msg.hpp
 * @brief FIPS 205 internal · 设备侧消息长度门禁（禁止静默截断）。
 *
 * Host 已用 host_io.hpp 拒绝超长；本头给 device/shard 兜底。
 * 不使用 __aicore__ 关键字，便于 CPU 孪生与 ccec 共用。
 */
#pragma once

#include "f205_slhdsa_internal/params.hpp"

namespace f205_slhdsa_internal {

inline bool DeviceMsgLenOk(uint32_t mlen)
{
    return mlen <= kMaxInternalMsgBytes;
}

} // namespace f205_slhdsa_internal
