/*
 * FIPS 205 SLH-DSA-SHAKE-128s/f · Host smoke（liboqs 交叉）
 *
 * 验收：
 *   - KeyGen 成功；pk/sk 尺寸匹配；非全零
 *   - Sign 成功；σ 尺寸匹配
 *   - Verify accept；篡改 message → reject
 *
 * 中文注释与实现同轮：本探针只证明 Host 冷启动路径与参数尺寸，
 * 不声称 AscendC Device / 自研 WOTS+/FORS 已齐。
 */

#define _POSIX_C_SOURCE 200809L

#include <oqs/oqs.h>

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static int nonzero(const uint8_t *p, size_t n)
{
  size_t i;
  for (i = 0; i < n; i++) {
    if (p[i] != 0) {
      return 1;
    }
  }
  return 0;
}

static int run_alg(const char *alg_name, size_t expect_pk, size_t expect_sk,
                   size_t expect_sig)
{
  OQS_SIG *sig = NULL;
  uint8_t *pk = NULL;
  uint8_t *sk = NULL;
  uint8_t *signature = NULL;
  uint8_t message[32];
  uint8_t bad_message[32];
  size_t signature_len = 0;
  OQS_STATUS rc;
  int ok = 0;

  printf("== %s ==\n", alg_name);

  if (!OQS_SIG_alg_is_enabled(alg_name)) {
    fprintf(stderr, "FAIL: alg disabled: %s\n", alg_name);
    return 1;
  }

  sig = OQS_SIG_new(alg_name);
  if (sig == NULL) {
    fprintf(stderr, "FAIL: OQS_SIG_new\n");
    return 1;
  }

  if (sig->length_public_key != expect_pk ||
      sig->length_secret_key != expect_sk ||
      sig->length_signature != expect_sig) {
    fprintf(stderr,
            "FAIL: size mismatch pk=%zu/%zu sk=%zu/%zu sig=%zu/%zu\n",
            sig->length_public_key, expect_pk, sig->length_secret_key,
            expect_sk, sig->length_signature, expect_sig);
    goto cleanup;
  }

  pk = malloc(sig->length_public_key);
  sk = malloc(sig->length_secret_key);
  signature = malloc(sig->length_signature);
  if (pk == NULL || sk == NULL || signature == NULL) {
    fprintf(stderr, "FAIL: malloc\n");
    goto cleanup;
  }

  memset(message, 0xA5, sizeof(message));
  memcpy(bad_message, message, sizeof(message));
  bad_message[0] ^= 0x01;

  rc = OQS_SIG_keypair(sig, pk, sk);
  if (rc != OQS_SUCCESS || !nonzero(pk, sig->length_public_key) ||
      !nonzero(sk, sig->length_secret_key)) {
    fprintf(stderr, "FAIL: keypair rc=%d\n", (int)rc);
    goto cleanup;
  }

  signature_len = sig->length_signature;
  rc = OQS_SIG_sign(sig, signature, &signature_len, message, sizeof(message),
                    sk);
  if (rc != OQS_SUCCESS || signature_len != expect_sig) {
    fprintf(stderr, "FAIL: sign rc=%d len=%zu\n", (int)rc, signature_len);
    goto cleanup;
  }

  rc = OQS_SIG_verify(sig, message, sizeof(message), signature, signature_len,
                      pk);
  if (rc != OQS_SUCCESS) {
    fprintf(stderr, "FAIL: verify accept rc=%d\n", (int)rc);
    goto cleanup;
  }

  rc = OQS_SIG_verify(sig, bad_message, sizeof(bad_message), signature,
                      signature_len, pk);
  if (rc == OQS_SUCCESS) {
    fprintf(stderr, "FAIL: verify should reject tampered message\n");
    goto cleanup;
  }

  printf("PASS %s pk=%zu sk=%zu sig=%zu\n", alg_name, expect_pk, expect_sk,
         expect_sig);
  ok = 1;

cleanup:
  OQS_SIG_free(sig);
  free(pk);
  free(sk);
  free(signature);
  return ok ? 0 : 1;
}

int main(void)
{
  struct timespec t0, t1;
  double elapsed;
  int rc = 0;

  clock_gettime(CLOCK_MONOTONIC, &t0);

  rc |= run_alg(OQS_SIG_alg_slh_dsa_pure_shake_128s, 32, 64, 7856);
  rc |= run_alg(OQS_SIG_alg_slh_dsa_pure_shake_128f, 32, 64, 17088);

  clock_gettime(CLOCK_MONOTONIC, &t1);
  elapsed = (double)(t1.tv_sec - t0.tv_sec) +
            (double)(t1.tv_nsec - t0.tv_nsec) / 1e9;
  printf("elapsed_sec=%.2f\n", elapsed);

  return rc == 0 ? 0 : 1;
}
