/*
 * Host golden：liboqs SLH-DSA-SHA2 · F / HashF（prm->h_f）
 *
 * 读 input/{meta,x,lengths}.bin（与 gen_data 布局一致：
 *   row = PK.seed[n] ‖ ADRS[32] ‖ M1[n]），
 * 对每条调用 liboqs sha2_256_f（经 prm->h_f），写：
 *   output/golden_y_liboqs.bin
 *   cases/<active>/golden_y_liboqs.bin（若 argv[2] 给出 case 目录）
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
    perror(path);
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
    perror(path);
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
    return &slh_dsa_sha2_128s;
  }
  if (strcmp(param, "128f") == 0) {
    return &slh_dsa_sha2_128f;
  }
  if (strcmp(param, "192s") == 0) {
    return &slh_dsa_sha2_192s;
  }
  if (strcmp(param, "192f") == 0) {
    return &slh_dsa_sha2_192f;
  }
  if (strcmp(param, "256s") == 0) {
    return &slh_dsa_sha2_256s;
  }
  if (strcmp(param, "256f") == 0) {
    return &slh_dsa_sha2_256f;
  }
  return NULL;
}

int main(int argc, char **argv)
{
  const char *param = (argc > 1) ? argv[1] : "128f";
  const char *case_dir = (argc > 2) ? argv[2] : NULL;
  const slh_param_t *prm = pick_prm(param);
  if (!prm) {
    fprintf(stderr, "bad param %s\n", param);
    return 2;
  }
  const size_t n = prm->n;

  uint32_t meta[3];
  if (read_bin("input/meta.bin", meta, sizeof(meta))) {
    return 1;
  }
  const uint32_t batch = meta[0];
  const uint32_t max_msg = meta[1];
  const uint32_t out_len = meta[2];
  if (batch == 0 || out_len != n || max_msg < n + 32 + n) {
    fprintf(stderr, "bad meta batch=%u max=%u out=%u n=%zu\n", batch, max_msg, out_len, n);
    return 1;
  }

  uint8_t *x = (uint8_t *)malloc((size_t)batch * max_msg);
  uint32_t *lengths = (uint32_t *)malloc((size_t)batch * sizeof(uint32_t));
  uint8_t *out = (uint8_t *)malloc((size_t)batch * out_len);
  if (!x || !lengths || !out) {
    free(x);
    free(lengths);
    free(out);
    return 1;
  }
  if (read_bin("input/x.bin", x, (size_t)batch * max_msg) ||
      read_bin("input/lengths.bin", lengths, (size_t)batch * sizeof(uint32_t))) {
    free(x);
    free(lengths);
    free(out);
    return 1;
  }

  for (uint32_t i = 0; i < batch; i++) {
    if (lengths[i] < n + 32 + n) {
      fprintf(stderr, "row %u short len=%u\n", i, lengths[i]);
      free(x);
      free(lengths);
      free(out);
      return 1;
    }
    const uint8_t *row = x + (size_t)i * max_msg;
    const uint8_t *pk_seed = row;
    const uint8_t *adrs = row + n;
    const uint8_t *m1 = row + n + 32;

    uint8_t pk[2 * SLH_MAX_N];
    memset(pk, 0, sizeof(pk));
    memcpy(pk, pk_seed, n);

    slh_var_t var;
    memset(&var, 0, sizeof(var));
    prm->mk_var(&var, pk, NULL, prm);
    memcpy(var.adrs->u8, adrs, 32);
    prm->h_f(&var, out + (size_t)i * out_len, m1);
  }

  if (write_bin("output/golden_y_liboqs.bin", out, (size_t)batch * out_len)) {
    free(x);
    free(lengths);
    free(out);
    return 1;
  }
  if (case_dir) {
    char path[512];
    snprintf(path, sizeof(path), "%s/golden_y_liboqs.bin", case_dir);
    if (write_bin(path, out, (size_t)batch * out_len)) {
      free(x);
      free(lengths);
      free(out);
      return 1;
    }
  }

  printf("GOLDEN_LIBOQS %s HashF batch=%u n=%zu\n", slh_alg_id(prm), batch, n);
  free(x);
  free(lengths);
  free(out);
  return 0;
}
