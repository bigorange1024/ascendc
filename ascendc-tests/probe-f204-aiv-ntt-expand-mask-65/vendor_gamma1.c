/* Vendor twin: poly_uniform_gamma1 only (needs shake stream). */
#include "params.h"
#include "poly.h"
#include "symmetric.h"
#include "fips202.h"

void polyz_unpack(poly *r, const uint8_t *a); /* from packing extract — define below */

#if GAMMA1 == (1 << 19)
void polyz_unpack(poly *r, const uint8_t *a)
{
  unsigned int i;
  for (i = 0; i < N / 2; ++i) {
    r->coeffs[2 * i + 0] = a[5 * i + 0];
    r->coeffs[2 * i + 0] |= (uint32_t)a[5 * i + 1] << 8;
    r->coeffs[2 * i + 0] |= (uint32_t)a[5 * i + 2] << 16;
    r->coeffs[2 * i + 0] &= 0xFFFFF;
    r->coeffs[2 * i + 1] = a[5 * i + 2] >> 4;
    r->coeffs[2 * i + 1] |= (uint32_t)a[5 * i + 3] << 4;
    r->coeffs[2 * i + 1] |= (uint32_t)a[5 * i + 4] << 12;
    r->coeffs[2 * i + 0] = GAMMA1 - r->coeffs[2 * i + 0];
    r->coeffs[2 * i + 1] = GAMMA1 - r->coeffs[2 * i + 1];
  }
}
#endif

#define POLY_UNIFORM_GAMMA1_NBLOCKS \
  ((POLYZ_PACKEDBYTES + STREAM256_BLOCKBYTES - 1) / STREAM256_BLOCKBYTES)

void poly_uniform_gamma1(poly *a, const uint8_t seed[CRHBYTES], uint16_t nonce)
{
  uint8_t buf[POLY_UNIFORM_GAMMA1_NBLOCKS * STREAM256_BLOCKBYTES];
  stream256_state state;
  stream256_init(&state, seed, nonce);
  stream256_squeezeblocks(buf, POLY_UNIFORM_GAMMA1_NBLOCKS, &state);
  stream256_release(&state);
  polyz_unpack(a, buf);
}
