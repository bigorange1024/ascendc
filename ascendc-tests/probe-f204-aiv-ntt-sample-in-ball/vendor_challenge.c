/* Vendor twin: poly_challenge (SampleInBall). */
#include "params.h"
#include "poly.h"
#include "fips202.h"
#include <stdint.h>

void poly_challenge(poly *c, const uint8_t seed[CTILDEBYTES])
{
  unsigned int i, b, pos;
  uint64_t signs;
  uint8_t buf[SHAKE256_RATE];
  shake256incctx state;

  shake256_inc_init(&state);
  shake256_inc_absorb(&state, seed, CTILDEBYTES);
  shake256_inc_finalize(&state);
  shake256_squeezeblocks(buf, 1, &state);

  signs = 0;
  for (i = 0; i < 8; ++i)
    signs |= (uint64_t)buf[i] << 8 * i;
  pos = 8;

  for (i = 0; i < N; ++i)
    c->coeffs[i] = 0;
  for (i = N - TAU; i < N; ++i) {
    do {
      if (pos >= SHAKE256_RATE) {
        shake256_squeezeblocks(buf, 1, &state);
        pos = 0;
      }
      b = buf[pos++];
    } while (b > i);

    c->coeffs[i] = c->coeffs[b];
    c->coeffs[b] = 1 - 2 * (signs & 1);
    signs >>= 1;
  }
  shake256_inc_ctx_release(&state);
}
