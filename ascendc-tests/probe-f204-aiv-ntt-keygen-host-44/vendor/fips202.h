#ifndef FIPS202_H
#define FIPS202_H
#include <stddef.h>
#include <stdint.h>
#include "sha3.h"
#define SHAKE128_RATE 168
#define SHAKE256_RATE 136
typedef sha3_ctx_t shake128incctx;
typedef sha3_ctx_t shake256incctx;
void shake128(uint8_t *out, size_t outlen, const uint8_t *in, size_t inlen);
void shake256(uint8_t *out, size_t outlen, const uint8_t *in, size_t inlen);
void shake128_inc_init(shake128incctx *s);
void shake128_inc_absorb(shake128incctx *s, const uint8_t *in, size_t inlen);
void shake128_inc_finalize(shake128incctx *s);
void shake128_inc_squeeze(uint8_t *out, size_t outlen, shake128incctx *s);
void shake128_inc_ctx_release(shake128incctx *s);
void shake128_inc_ctx_clone(shake128incctx *d, const shake128incctx *s);
void shake128_inc_ctx_reset(shake128incctx *s);
void shake256_inc_init(shake256incctx *s);
void shake256_inc_absorb(shake256incctx *s, const uint8_t *in, size_t inlen);
void shake256_inc_finalize(shake256incctx *s);
void shake256_inc_squeeze(uint8_t *out, size_t outlen, shake256incctx *s);
void shake256_inc_ctx_release(shake256incctx *s);
void shake256_inc_ctx_clone(shake256incctx *d, const shake256incctx *s);
void shake256_inc_ctx_reset(shake256incctx *s);
#define shake128_squeezeblocks(OUT, NBLOCKS, STATE) \
  shake128_inc_squeeze((OUT), (size_t)(NBLOCKS) * SHAKE128_RATE, (STATE))
#define shake256_squeezeblocks(OUT, NBLOCKS, STATE) \
  shake256_inc_squeeze((OUT), (size_t)(NBLOCKS) * SHAKE256_RATE, (STATE))
#endif
