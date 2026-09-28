/* Minimal vendor twin: only z/w1/sig pack for ML-DSA-87 cross-check. */
#include "params.h"
#include "poly.h"
#include "polyvec.h"
#include "packing.h"

/* --- from poly.c (γ1=2^19 / γ2=(q-1)/32 branches only) --- */
void polyz_pack(uint8_t *r, const poly *a)
{
  unsigned int i;
  uint32_t t[4];
  for (i = 0; i < N / 2; ++i) {
    t[0] = GAMMA1 - a->coeffs[2 * i + 0];
    t[1] = GAMMA1 - a->coeffs[2 * i + 1];
    r[5 * i + 0] = t[0];
    r[5 * i + 1] = t[0] >> 8;
    r[5 * i + 2] = t[0] >> 16;
    r[5 * i + 2] |= t[1] << 4;
    r[5 * i + 3] = t[1] >> 4;
    r[5 * i + 4] = t[1] >> 12;
  }
}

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

void polyw1_pack(uint8_t *r, const poly *a)
{
  unsigned int i;
  for (i = 0; i < N / 2; ++i)
    r[i] = a->coeffs[2 * i + 0] | (a->coeffs[2 * i + 1] << 4);
}

/* --- from packing.c --- */
void pack_sig(uint8_t sig[CRYPTO_BYTES], const uint8_t c[CTILDEBYTES], const polyvecl *z,
              const polyveck *h)
{
  unsigned int i, j, k;
  for (i = 0; i < CTILDEBYTES; ++i)
    sig[i] = c[i];
  sig += CTILDEBYTES;
  for (i = 0; i < L; ++i)
    polyz_pack(sig + i * POLYZ_PACKEDBYTES, &z->vec[i]);
  sig += L * POLYZ_PACKEDBYTES;
  for (i = 0; i < OMEGA + K; ++i)
    sig[i] = 0;
  k = 0;
  for (i = 0; i < K; ++i) {
    for (j = 0; j < N; ++j)
      if (h->vec[i].coeffs[j] != 0)
        sig[k++] = j;
    sig[OMEGA + i] = k;
  }
}

int unpack_sig(uint8_t c[CTILDEBYTES], polyvecl *z, polyveck *h, const uint8_t sig[CRYPTO_BYTES])
{
  unsigned int i, j, k;
  for (i = 0; i < CTILDEBYTES; ++i)
    c[i] = sig[i];
  sig += CTILDEBYTES;
  for (i = 0; i < L; ++i)
    polyz_unpack(&z->vec[i], sig + i * POLYZ_PACKEDBYTES);
  sig += L * POLYZ_PACKEDBYTES;
  k = 0;
  for (i = 0; i < K; ++i) {
    for (j = 0; j < N; ++j)
      h->vec[i].coeffs[j] = 0;
    if (sig[OMEGA + i] < k || sig[OMEGA + i] > OMEGA)
      return 1;
    for (j = k; j < sig[OMEGA + i]; ++j) {
      if (j > k && sig[j] <= sig[j - 1])
        return 1;
      h->vec[i].coeffs[sig[j]] = 1;
    }
    k = sig[OMEGA + i];
  }
  for (j = k; j < OMEGA; ++j)
    if (sig[j])
      return 1;
  return 0;
}
