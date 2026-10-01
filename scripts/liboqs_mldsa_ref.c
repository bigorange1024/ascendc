/**
 * liboqs_mldsa_ref — ML-DSA-44/65/87 internal I/O 黑盒（对齐 incubating 设备）。
 *
 * 子命令：
 *   keygen         <pk.bin> <sk.bin> <hex64_seed32>
 *   sign_internal  <sk.bin> <msg.bin> <rnd.bin> <sig.bin>
 *   verify_internal <pk.bin> <msg.bin> <sig.bin>   # exit 0=accept, 1=reject
 *
 * 参数：--param 44|65|87 或环境变量 MLDSA_PARAM（默认 87）
 *
 * KeyGen：OQS_randombytes_custom_algorithm 注入 ξ(32)，再 OQS_SIG_keypair
 *   （= FIPS 204 KeyGen_internal(ξ)）。
 * Sign/Verify：直接调 pqcrystals_*_ref_{signature,verify}_internal（prelen=0）。
 */
#include <oqs/oqs.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    const char *alg_name;
    const char *param_tag;
    size_t pk_len;
    size_t sk_len;
    size_t sig_len;
    size_t seed_len;
    size_t rnd_len;
    int (*sign_internal)(uint8_t *, size_t *, const uint8_t *, size_t, const uint8_t *,
                         size_t, const uint8_t *, const uint8_t *);
    int (*verify_internal)(const uint8_t *, size_t, const uint8_t *, size_t, const uint8_t *,
                           size_t, const uint8_t *);
} MldsaCtx;

/* Exported by liboqs.so (pqcrystals dilithium ref). */
extern int pqcrystals_ml_dsa_44_ref_signature_internal(
    uint8_t *sig, size_t *siglen, const uint8_t *m, size_t mlen, const uint8_t *pre,
    size_t prelen, const uint8_t *rnd, const uint8_t *sk);
extern int pqcrystals_ml_dsa_44_ref_verify_internal(const uint8_t *sig, size_t siglen,
                                                    const uint8_t *m, size_t mlen,
                                                    const uint8_t *pre, size_t prelen,
                                                    const uint8_t *pk);
extern int pqcrystals_ml_dsa_65_ref_signature_internal(
    uint8_t *sig, size_t *siglen, const uint8_t *m, size_t mlen, const uint8_t *pre,
    size_t prelen, const uint8_t *rnd, const uint8_t *sk);
extern int pqcrystals_ml_dsa_65_ref_verify_internal(const uint8_t *sig, size_t siglen,
                                                    const uint8_t *m, size_t mlen,
                                                    const uint8_t *pre, size_t prelen,
                                                    const uint8_t *pk);
extern int pqcrystals_ml_dsa_87_ref_signature_internal(
    uint8_t *sig, size_t *siglen, const uint8_t *m, size_t mlen, const uint8_t *pre,
    size_t prelen, const uint8_t *rnd, const uint8_t *sk);
extern int pqcrystals_ml_dsa_87_ref_verify_internal(const uint8_t *sig, size_t siglen,
                                                    const uint8_t *m, size_t mlen,
                                                    const uint8_t *pre, size_t prelen,
                                                    const uint8_t *pk);

static uint8_t g_seed[32];
static int g_seed_ready = 0;

static void inject_seed_rng(uint8_t *out, size_t n)
{
    if (g_seed_ready && n == sizeof(g_seed)) {
        memcpy(out, g_seed, sizeof(g_seed));
        g_seed_ready = 0;
        return;
    }
    /* Unexpected extra draw: fill zeros (should not happen for KeyGen_internal). */
    memset(out, 0, n);
}

static int hex_nibble(char c)
{
    if (c >= '0' && c <= '9')
        return c - '0';
    if (c >= 'a' && c <= 'f')
        return c - 'a' + 10;
    if (c >= 'A' && c <= 'F')
        return c - 'A' + 10;
    return -1;
}

static int parse_hex_n(const char *hex, uint8_t *out, size_t n)
{
    if (hex == NULL || strlen(hex) != 2 * n)
        return -1;
    for (size_t i = 0; i < n; i++) {
        int hi = hex_nibble(hex[2 * i]);
        int lo = hex_nibble(hex[2 * i + 1]);
        if (hi < 0 || lo < 0)
            return -1;
        out[i] = (uint8_t)((hi << 4) | lo);
    }
    return 0;
}

static int write_file(const char *path, const uint8_t *buf, size_t len)
{
    FILE *fp = fopen(path, "wb");
    if (fp == NULL) {
        perror(path);
        return -1;
    }
    if (fwrite(buf, 1, len, fp) != len) {
        fclose(fp);
        fprintf(stderr, "short write: %s\n", path);
        return -1;
    }
    fclose(fp);
    return 0;
}

static int read_file_exact(const char *path, uint8_t *buf, size_t len)
{
    FILE *fp = fopen(path, "rb");
    if (fp == NULL) {
        perror(path);
        return -1;
    }
    if (fread(buf, 1, len, fp) != len) {
        fclose(fp);
        fprintf(stderr, "short read: %s (need %zu)\n", path, len);
        return -1;
    }
    fclose(fp);
    return 0;
}

static uint8_t *read_file_all(const char *path, size_t *out_len)
{
    FILE *fp = fopen(path, "rb");
    if (fp == NULL) {
        perror(path);
        return NULL;
    }
    if (fseek(fp, 0, SEEK_END) != 0) {
        fclose(fp);
        return NULL;
    }
    long sz = ftell(fp);
    if (sz < 0) {
        fclose(fp);
        return NULL;
    }
    if (fseek(fp, 0, SEEK_SET) != 0) {
        fclose(fp);
        return NULL;
    }
    uint8_t *buf = (uint8_t *)malloc((size_t)sz);
    if (buf == NULL) {
        fclose(fp);
        return NULL;
    }
    if (fread(buf, 1, (size_t)sz, fp) != (size_t)sz) {
        free(buf);
        fclose(fp);
        fprintf(stderr, "short read: %s\n", path);
        return NULL;
    }
    fclose(fp);
    *out_len = (size_t)sz;
    return buf;
}

static int resolve_param(const char *param, MldsaCtx *ctx)
{
    memset(ctx, 0, sizeof(*ctx));
    ctx->seed_len = 32;
    ctx->rnd_len = 32;
    if (param == NULL)
        return -1;
    if (strcmp(param, "44") == 0 || strcmp(param, "ml-dsa-44") == 0
        || strcmp(param, "ML-DSA-44") == 0) {
        ctx->alg_name = OQS_SIG_alg_ml_dsa_44;
        ctx->param_tag = "44";
        ctx->pk_len = 1312;
        ctx->sk_len = 2560;
        ctx->sig_len = 2420;
        ctx->sign_internal = pqcrystals_ml_dsa_44_ref_signature_internal;
        ctx->verify_internal = pqcrystals_ml_dsa_44_ref_verify_internal;
        return 0;
    }
    if (strcmp(param, "65") == 0 || strcmp(param, "ml-dsa-65") == 0
        || strcmp(param, "ML-DSA-65") == 0) {
        ctx->alg_name = OQS_SIG_alg_ml_dsa_65;
        ctx->param_tag = "65";
        ctx->pk_len = 1952;
        ctx->sk_len = 4032;
        ctx->sig_len = 3309;
        ctx->sign_internal = pqcrystals_ml_dsa_65_ref_signature_internal;
        ctx->verify_internal = pqcrystals_ml_dsa_65_ref_verify_internal;
        return 0;
    }
    if (strcmp(param, "87") == 0 || strcmp(param, "ml-dsa-87") == 0
        || strcmp(param, "ML-DSA-87") == 0) {
        ctx->alg_name = OQS_SIG_alg_ml_dsa_87;
        ctx->param_tag = "87";
        ctx->pk_len = 2592;
        ctx->sk_len = 4896;
        ctx->sig_len = 4627;
        ctx->sign_internal = pqcrystals_ml_dsa_87_ref_signature_internal;
        ctx->verify_internal = pqcrystals_ml_dsa_87_ref_verify_internal;
        return 0;
    }
    return -1;
}

static int cmd_keygen(MldsaCtx *ctx, int argc, char **argv)
{
    if (argc != 5) {
        fprintf(stderr, "usage: %s [--param N] keygen <pk.bin> <sk.bin> <hex64_seed32>\n",
                argv[0]);
        return 1;
    }
    if (parse_hex_n(argv[4], g_seed, ctx->seed_len) != 0) {
        fprintf(stderr, "[liboqs_mldsa_ref] bad seed hex (want %zu bytes)\n", ctx->seed_len);
        return 1;
    }
    g_seed_ready = 1;
    OQS_randombytes_custom_algorithm(inject_seed_rng);

    OQS_SIG *sig = OQS_SIG_new(ctx->alg_name);
    if (sig == NULL) {
        fprintf(stderr, "[liboqs_mldsa_ref] OQS_SIG_new(%s) failed\n", ctx->alg_name);
        return 1;
    }
    if (sig->length_public_key != ctx->pk_len || sig->length_secret_key != ctx->sk_len) {
        fprintf(stderr, "[liboqs_mldsa_ref] unexpected lengths pk=%zu sk=%zu\n",
                sig->length_public_key, sig->length_secret_key);
        OQS_SIG_free(sig);
        return 1;
    }

    uint8_t *pk = (uint8_t *)malloc(ctx->pk_len);
    uint8_t *sk = (uint8_t *)malloc(ctx->sk_len);
    int rc = 1;
    if (pk == NULL || sk == NULL) {
        fprintf(stderr, "oom\n");
        goto done;
    }
    if (OQS_SIG_keypair(sig, pk, sk) != OQS_SUCCESS) {
        fprintf(stderr, "[liboqs_mldsa_ref] keypair failed\n");
        goto done;
    }
    if (g_seed_ready != 0) {
        fprintf(stderr, "[liboqs_mldsa_ref] seed not consumed (unexpected RNG)\n");
        goto done;
    }
    if (write_file(argv[2], pk, ctx->pk_len) != 0 || write_file(argv[3], sk, ctx->sk_len) != 0)
        goto done;
    fprintf(stderr, "[liboqs_mldsa_ref] keygen OK param=%s pk=%zu sk=%zu\n", ctx->param_tag,
            ctx->pk_len, ctx->sk_len);
    rc = 0;
done:
    free(pk);
    free(sk);
    OQS_SIG_free(sig);
    return rc;
}

static int cmd_sign_internal(MldsaCtx *ctx, int argc, char **argv)
{
    if (argc != 6) {
        fprintf(stderr,
                "usage: %s [--param N] sign_internal <sk.bin> <msg.bin> <rnd.bin> <sig.bin>\n",
                argv[0]);
        return 1;
    }
    uint8_t *sk = (uint8_t *)malloc(ctx->sk_len);
    uint8_t *rnd = (uint8_t *)malloc(ctx->rnd_len);
    uint8_t *sig = (uint8_t *)malloc(ctx->sig_len);
    size_t mlen = 0;
    uint8_t *msg = NULL;
    int rc = 1;
    if (sk == NULL || rnd == NULL || sig == NULL) {
        fprintf(stderr, "oom\n");
        goto done;
    }
    if (read_file_exact(argv[2], sk, ctx->sk_len) != 0)
        goto done;
    if (read_file_exact(argv[4], rnd, ctx->rnd_len) != 0)
        goto done;
    msg = read_file_all(argv[3], &mlen);
    if (msg == NULL)
        goto done;

    size_t siglen = ctx->sig_len;
    if (ctx->sign_internal(sig, &siglen, msg, mlen, NULL, 0, rnd, sk) != 0) {
        fprintf(stderr, "[liboqs_mldsa_ref] signature_internal failed\n");
        goto done;
    }
    if (siglen != ctx->sig_len) {
        fprintf(stderr, "[liboqs_mldsa_ref] siglen=%zu want %zu\n", siglen, ctx->sig_len);
        goto done;
    }
    if (write_file(argv[5], sig, ctx->sig_len) != 0)
        goto done;
    fprintf(stderr, "[liboqs_mldsa_ref] sign_internal OK param=%s mlen=%zu sig=%zu\n",
            ctx->param_tag, mlen, ctx->sig_len);
    rc = 0;
done:
    free(sk);
    free(rnd);
    free(sig);
    free(msg);
    return rc;
}

static int cmd_verify_internal(MldsaCtx *ctx, int argc, char **argv)
{
    if (argc != 5) {
        fprintf(stderr, "usage: %s [--param N] verify_internal <pk.bin> <msg.bin> <sig.bin>\n",
                argv[0]);
        return 1;
    }
    uint8_t *pk = (uint8_t *)malloc(ctx->pk_len);
    uint8_t *sig = (uint8_t *)malloc(ctx->sig_len);
    size_t mlen = 0;
    uint8_t *msg = NULL;
    int rc = 2;
    if (pk == NULL || sig == NULL) {
        fprintf(stderr, "oom\n");
        goto done;
    }
    if (read_file_exact(argv[2], pk, ctx->pk_len) != 0)
        goto done;
    if (read_file_exact(argv[4], sig, ctx->sig_len) != 0)
        goto done;
    msg = read_file_all(argv[3], &mlen);
    if (msg == NULL)
        goto done;

    int vr = ctx->verify_internal(sig, ctx->sig_len, msg, mlen, NULL, 0, pk);
    if (vr == 0) {
        fprintf(stderr, "[liboqs_mldsa_ref] verify_internal ACCEPT param=%s mlen=%zu\n",
                ctx->param_tag, mlen);
        rc = 0;
    } else {
        fprintf(stderr, "[liboqs_mldsa_ref] verify_internal REJECT param=%s mlen=%zu\n",
                ctx->param_tag, mlen);
        rc = 1;
    }
done:
    free(pk);
    free(sig);
    free(msg);
    return rc;
}

static void usage(const char *argv0)
{
    fprintf(stderr,
            "usage: %s [--param 44|65|87] <keygen|sign_internal|verify_internal> ...\n"
            "  env MLDSA_PARAM also accepted\n",
            argv0);
}

int main(int argc, char **argv)
{
    const char *param = getenv("MLDSA_PARAM");
    if (param == NULL || param[0] == '\0')
        param = "87";

    int argi = 1;
    if (argc >= 3 && strcmp(argv[1], "--param") == 0) {
        param = argv[2];
        argi = 3;
    }
    if (argc - argi < 1) {
        usage(argv[0]);
        return 1;
    }

    MldsaCtx ctx;
    if (resolve_param(param, &ctx) != 0) {
        fprintf(stderr, "[liboqs_mldsa_ref] invalid param=%s (want 44|65|87)\n", param);
        return 1;
    }

    /* Rebuild argv slice for subcommands: argv[0] stays program name. */
    int sub_argc = argc - argi + 1;
    char **sub_argv = (char **)malloc((size_t)sub_argc * sizeof(char *));
    if (sub_argv == NULL)
        return 1;
    sub_argv[0] = argv[0];
    for (int i = 1; i < sub_argc; i++)
        sub_argv[i] = argv[argi + i - 1];

    const char *cmd = sub_argv[1];
    int rc;
    if (strcmp(cmd, "keygen") == 0) {
        rc = cmd_keygen(&ctx, sub_argc, sub_argv);
    } else if (strcmp(cmd, "sign_internal") == 0) {
        rc = cmd_sign_internal(&ctx, sub_argc, sub_argv);
    } else if (strcmp(cmd, "verify_internal") == 0) {
        rc = cmd_verify_internal(&ctx, sub_argc, sub_argv);
    } else {
        usage(argv[0]);
        rc = 1;
    }
    free(sub_argv);
    return rc;
}
