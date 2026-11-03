/**
 * 测试用随机字节源（portable）。
 *
 * 仅 Host 参考 / 基准输入准备；不计时。
 */
#include "adapters.h"

#include <errno.h>
#include <sys/random.h>

int pqc_internal_randombytes(uint8_t* output, size_t output_size) {
    size_t offset = 0;
    while (offset < output_size) {
        const ssize_t count = getrandom(output + offset, output_size - offset, 0);
        if (count > 0) {
            offset += (size_t) count;
        } else if (count < 0 && errno == EINTR) {
            continue;
        } else {
            return -1;
        }
    }
    return 0;
}

/* PQ Code Package's portable ML-KEM and ML-DSA frontends consume this symbol. */
int randombytes(uint8_t* output, size_t output_size) {
    return pqc_internal_randombytes(output, output_size);
}
