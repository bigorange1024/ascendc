/**
 * @file host_io.hpp
 * @brief FIPS 205 SLH-DSA_internal · Host 侧 I/O 契约与校验。
 *
 * 用户可见输入/输出（对齐 FIPS204 internal 习惯）：
 * - KeyGen_internal: seeds(3n) → pk(2n), sk(4n)
 * - Sign_internal:   sk(4n), msg(mlen), addrnd(n) → sig(固定长)
 * - Verify_internal: pk(2n), msg(mlen), sig(固定长) → ok(4B: 1=accept, 0=reject)
 *
 * phase / 编排 meta / 最大签名垫片 属于 Host/设备内部控制，不得作为算法用户 I/O。
 */
#pragma once

#include "f205_slhdsa_internal/params.hpp"

#include <cstddef>
#include <cstdint>
#include <cstdio>

namespace f205_slhdsa_internal {

enum class IoError : int {
    Ok = 0,
    BadMsgLen = 10,
    BadSeedLen = 11,
    BadSkLen = 12,
    BadPkLen = 13,
    BadSigLen = 14,
    BadAddrndLen = 15
};

inline bool MsgLenOk(uint32_t mlen)
{
    /* 允许空消息；超过实现上限必须拒绝，禁止截断。 */
    return mlen <= kMaxInternalMsgBytes;
}

inline IoError CheckKeygenIn(size_t seedBytes, const Geom &g, uint32_t nSlots)
{
    return (seedBytes == static_cast<size_t>(g.seed) * nSlots) ? IoError::Ok : IoError::BadSeedLen;
}

inline IoError CheckSignIn(size_t skBytes, size_t msgBytes, size_t addrndBytes, uint32_t mlen,
                           const Geom &g, uint32_t nSlots)
{
    if (!MsgLenOk(mlen)) {
        return IoError::BadMsgLen;
    }
    if (skBytes != static_cast<size_t>(g.sk) * nSlots) {
        return IoError::BadSkLen;
    }
    if (msgBytes != static_cast<size_t>(mlen) * nSlots) {
        return IoError::BadMsgLen;
    }
    if (addrndBytes != static_cast<size_t>(g.n) * nSlots) {
        return IoError::BadAddrndLen;
    }
    return IoError::Ok;
}

inline IoError CheckVerifyIn(size_t pkBytes, size_t msgBytes, size_t sigBytes, uint32_t mlen,
                             const Geom &g, uint32_t nSlots)
{
    if (!MsgLenOk(mlen)) {
        return IoError::BadMsgLen;
    }
    if (pkBytes != static_cast<size_t>(g.pk) * nSlots) {
        return IoError::BadPkLen;
    }
    if (msgBytes != static_cast<size_t>(mlen) * nSlots) {
        return IoError::BadMsgLen;
    }
    if (sigBytes != static_cast<size_t>(g.sig) * nSlots) {
        return IoError::BadSigLen;
    }
    return IoError::Ok;
}

inline void PrintIoError(IoError e)
{
    switch (e) {
    case IoError::BadMsgLen:
        std::fprintf(stderr,
                     "[FAIL] FIPS205 internal: 消息长度非法（须 ≤%u，禁止截断）\n",
                     kMaxInternalMsgBytes);
        break;
    case IoError::BadSeedLen:
        std::fprintf(stderr, "[FAIL] FIPS205 KeyGen_internal: seeds 长度不符\n");
        break;
    case IoError::BadSkLen:
        std::fprintf(stderr, "[FAIL] FIPS205 Sign_internal: sk 长度不符\n");
        break;
    case IoError::BadPkLen:
        std::fprintf(stderr, "[FAIL] FIPS205 Verify_internal: pk 长度不符\n");
        break;
    case IoError::BadSigLen:
        std::fprintf(stderr, "[FAIL] FIPS205: 签名长度不符\n");
        break;
    case IoError::BadAddrndLen:
        std::fprintf(stderr, "[FAIL] FIPS205 Sign_internal: addrnd 长度不符\n");
        break;
    default:
        break;
    }
}

} // namespace f205_slhdsa_internal
