/*
 * Host golden：liboqs SLH-DSA-SHAKE KeyGen / Sign_internal / Verify_internal / WOTS leaf0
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

static const slh_param_t *pick_prm(const char *param)
{
  if (strcmp(param, "128s") == 0) {
    return &slh_dsa_shake_128s;
  }
  if (strcmp(param, "128f") == 0) {
    return &slh_dsa_shake_128f;
  }
  if (strcmp(param, "192s") == 0) {
    return &slh_dsa_shake_192s;
  }
  if (strcmp(param, "192f") == 0) {
    return &slh_dsa_shake_192f;
  }
  if (strcmp(param, "256s") == 0) {
    return &slh_dsa_shake_256s;
  }
  if (strcmp(param, "256f") == 0) {
    return &slh_dsa_shake_256f;
  }
  return NULL;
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
  const slh_param_t *prm = pick_prm(param);
  if (!prm) {
    fprintf(stderr, "bad param %s\n", param);
    return 2;
  }
  const size_t n = prm->n;
  const size_t pk_sz = 2 * n;
  const size_t sk_sz = 4 * n;
  const size_t seed_sz = 3 * n;
  const size_t sig_sz = slh_sig_sz(prm);

  if (strcmp(mode, "keygen") == 0) {
    uint8_t seeds[96], pk[64], sk[128];
    if (read_bin("input/seeds.bin", seeds, seed_sz)) {
      return 1;
    }
    slh_keygen_internal(sk, pk, seeds, seeds + n, seeds + 2 * n, prm);
    write_bin("input/golden_pk.bin", pk, pk_sz);
    write_bin("input/golden_sk.bin", sk, sk_sz);
    printf("GOLDEN %s keygen\n", slh_alg_id(prm));
    return 0;
  }

  if (strcmp(mode, "wots") == 0) {
    uint8_t seeds[96], pk[64] = {0}, sk[128] = {0}, wots[32];
    if (read_bin("input/seeds.bin", seeds, seed_sz)) {
      return 1;
    }
    wots_pkgen_leaf0(wots, seeds, seeds + 2 * n, prm);
    memcpy(pk, wots, n);
    write_bin("input/golden_pk.bin", pk, pk_sz);
    write_bin("input/golden_sk.bin", sk, sk_sz);
    printf("GOLDEN %s wots\n", slh_alg_id(prm));
    return 0;
  }

  if (strcmp(mode, "sign") == 0) {
    uint8_t sk[128], buf[32 + 32], msg[32], addrnd[32], *sig;
    size_t got;
    if (read_bin("input/sk.bin", sk, sk_sz) || read_bin("input/msg_addrnd.bin", buf, 32 + n)) {
      return 1;
    }
    memcpy(msg, buf, 32);
    memcpy(addrnd, buf + 32, n);
    sig = (uint8_t *)malloc(sig_sz);
    if (!sig) {
      return 1;
    }
    got = slh_sign_internal(sig, msg, 32, sk, addrnd, prm);
    if (got != sig_sz) {
      fprintf(stderr, "sign len %zu != %zu\n", got, sig_sz);
      free(sig);
      return 1;
    }
    write_bin("input/golden_sig.bin", sig, sig_sz);
    free(sig);
    printf("GOLDEN %s sign %zu\n", slh_alg_id(prm), sig_sz);
    return 0;
  }

  if (strcmp(mode, "verify") == 0) {
    uint8_t pk[64], msg[32], *sig;
    int ok;
    if (read_bin("input/pk.bin", pk, pk_sz) || read_bin("input/msg.bin", msg, 32)) {
      return 1;
    }
    sig = (uint8_t *)malloc(sig_sz);
    if (!sig || read_bin("input/sig.bin", sig, sig_sz)) {
      free(sig);
      return 1;
    }
    ok = slh_verify_internal(msg, 32, sig, sig_sz, pk, prm);
    {
      uint32_t v = ok ? 1u : 0u;
      write_bin("input/golden_verify.bin", &v, 4);
    }
    free(sig);
    printf("GOLDEN %s verify %d\n", slh_alg_id(prm), ok);
    return ok ? 0 : 1;
  }

  fprintf(stderr, "bad mode %s\n", mode);
  return 2;
}
