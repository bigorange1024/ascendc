/**
 * @file fips202_shim.c
 * @brief Incremental SHAKE128/256 over tiny_sha3（供 mldsa Host KeyGen vendor）。
 */
#include "fips202.h"

#include <string.h>

void shake128(uint8_t *out, size_t outlen, const uint8_t *in, size_t inlen)
{
    sha3_ctx_t c;
    shake128_init(&c);
    shake_update(&c, in, inlen);
    shake_xof(&c);
    shake_out(&c, out, outlen);
}

void shake256(uint8_t *out, size_t outlen, const uint8_t *in, size_t inlen)
{
    sha3_ctx_t c;
    shake256_init(&c);
    shake_update(&c, in, inlen);
    shake_xof(&c);
    shake_out(&c, out, outlen);
}

void shake128_inc_init(shake128incctx *s)
{
    shake128_init(s);
}

void shake128_inc_absorb(shake128incctx *s, const uint8_t *in, size_t inlen)
{
    shake_update(s, in, inlen);
}

void shake128_inc_finalize(shake128incctx *s)
{
    shake_xof(s);
}

void shake128_inc_squeeze(uint8_t *out, size_t outlen, shake128incctx *s)
{
    shake_out(s, out, outlen);
}

void shake128_inc_ctx_release(shake128incctx *s)
{
    (void)s;
}

void shake128_inc_ctx_clone(shake128incctx *d, const shake128incctx *s)
{
    *d = *s;
}

void shake128_inc_ctx_reset(shake128incctx *s)
{
    shake128_init(s);
}

void shake256_inc_init(shake256incctx *s)
{
    shake256_init(s);
}

void shake256_inc_absorb(shake256incctx *s, const uint8_t *in, size_t inlen)
{
    shake_update(s, in, inlen);
}

void shake256_inc_finalize(shake256incctx *s)
{
    shake_xof(s);
}

void shake256_inc_squeeze(uint8_t *out, size_t outlen, shake256incctx *s)
{
    shake_out(s, out, outlen);
}

void shake256_inc_ctx_release(shake256incctx *s)
{
    (void)s;
}

void shake256_inc_ctx_clone(shake256incctx *d, const shake256incctx *s)
{
    *d = *s;
}

void shake256_inc_ctx_reset(shake256incctx *s)
{
    shake256_init(s);
}
