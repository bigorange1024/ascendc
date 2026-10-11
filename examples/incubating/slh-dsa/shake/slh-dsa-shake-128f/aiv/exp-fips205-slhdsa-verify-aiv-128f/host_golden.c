/*
 * Host golden：liboqs KeyGen / Sign_internal / Verify_internal / WOTS leaf0
 */
#include "slh_adrs.h"
#include "slh_dsa.h"
#include "slh_param.h"
#include "slh_var.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int write_bin(const char *path, const void *p, size_t n)
{
  FILE *f = fopen(path, "wb");
  if (!f) {
    return 1;
  }
  if (fwrite(p, 1, n, f) != n) {
    fclose(f);
    return 1;
  }
  fclose(f);
  return 0;
}

static int read_bin(const char *path, void *p, size_t n)
{
  FILE *f = fopen(path, "rb");
  if (!f) {
    return 1;
  }
  if (fread(p, 1, n, f) != n) {
    fclose(f);
    return 1;
  }
  fclose(f);
  return 0;
}

static void wots_pkgen_leaf0(uint8_t *out, const uint8_t *sk_seed, const uint8_t *pk_seed,
                             const slh_param_t *prm)
{
  slh_var_t var;
  uint8_t sk[4 * 32];
  uint8_t tmp[SLH_MAX_LEN * SLH_MAX_N];
  uint32_t len1 = (8 * prm->n + (prm->lg_w - 1)) / prm->lg_w;
  uint32_t len = len1 + 3;
  uint32_t w1 = (1u << prm->lg_w) - 1u;
  uint32_t k;
  uint8_t *p;

  memcpy(sk, sk_seed, prm->n);
  memset(sk + prm->n, 0, prm->n);
  memcpy(sk + 2 * prm->n, pk_seed, prm->n);
  memset(sk + 3 * prm->n, 0, prm->n);
  prm->mk_var(&var, NULL, sk, prm);
  adrs_zero(&var);
  adrs_set_layer_address(&var, prm->d - 1);
  adrs_set_key_pair_address(&var, 0);
  p = tmp;
  for (k = 0; k < len; k++) {
    adrs_set_chain_address(&var, k);
    prm->wots_chain(&var, p, w1);
    p += prm->n;
  }
  adrs_set_type_and_clear_not_kp(&var, ADRS_WOTS_PK);
  prm->h_t(&var, out, tmp, len * prm->n);
}

int main(int argc, char **argv)
{
  const char *param = (argc > 1) ? argv[1] : "128f";
  const char *mode = (argc > 2) ? argv[2] : "keygen";
  const slh_param_t *prm =
      (strcmp(param, "128s") == 0) ? &slh_dsa_shake_128s : &slh_dsa_shake_128f;
  const size_t sig_sz = slh_sig_sz(prm);

  if (strcmp(mode, "keygen") == 0) {
    uint8_t seeds[48], pk[32], sk[64];
    if (read_bin("input/seeds.bin", seeds, 48)) {
      return 1;
    }
    slh_keygen_internal(sk, pk, seeds, seeds + 16, seeds + 32, prm);
    write_bin("input/golden_pk.bin", pk, 32);
    write_bin("input/golden_sk.bin", sk, 64);
    printf("GOLDEN %s keygen\n", slh_alg_id(prm));
    return 0;
  }

  if (strcmp(mode, "wots") == 0) {
    uint8_t seeds[48], pk[32] = {0}, sk[64] = {0}, wots[16];
    if (read_bin("input/seeds.bin", seeds, 48)) {
      return 1;
    }
    wots_pkgen_leaf0(wots, seeds, seeds + 32, prm);
    memcpy(pk, wots, 16);
    write_bin("input/golden_pk.bin", pk, 32);
    write_bin("input/golden_sk.bin", sk, 64);
    printf("GOLDEN %s wots\n", slh_alg_id(prm));
    return 0;
  }

  if (strcmp(mode, "sign") == 0) {
    uint8_t sk[64], msg[32], addrnd[16], *sig;
    size_t n;
    {
      uint8_t buf[48];
      if (read_bin("input/sk.bin", sk, 64) || read_bin("input/msg_addrnd.bin", buf, 48)) {
        return 1;
      }
      memcpy(msg, buf, 32);
      memcpy(addrnd, buf + 32, 16);
    }
    sig = (uint8_t *)malloc(sig_sz);
    n = slh_sign_internal(sig, msg, 32, sk, addrnd, prm);
    if (n != sig_sz) {
      fprintf(stderr, "sign len %zu != %zu\n", n, sig_sz);
      free(sig);
      return 1;
    }
    write_bin("input/golden_sig.bin", sig, sig_sz);
    printf("GOLDEN %s sign len=%zu\n", slh_alg_id(prm), n);
    free(sig);
    return 0;
  }

  if (strcmp(mode, "verify") == 0) {
    uint8_t pk[32], msg[32], *sig;
    uint32_t ok;
    if (read_bin("input/pk.bin", pk, 32) || read_bin("input/msg.bin", msg, 32)) {
      return 1;
    }
    sig = (uint8_t *)malloc(sig_sz);
    if (read_bin("input/sig.bin", sig, sig_sz)) {
      free(sig);
      return 1;
    }
    ok = (uint32_t)slh_verify_internal(msg, 32, sig, sig_sz, pk, prm);
    write_bin("input/golden_verify.bin", &ok, sizeof(ok));
    printf("GOLDEN %s verify=%u\n", slh_alg_id(prm), ok);
    free(sig);
    return 0;
  }

  fprintf(stderr, "unknown mode %s\n", mode);
  return 2;
}
