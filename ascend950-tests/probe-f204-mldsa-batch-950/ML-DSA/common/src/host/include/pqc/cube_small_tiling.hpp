/**
 * Cube（AIC）小核 tiling：列数 / batch / 工作区尺寸。
 *
 * 用于噪声 NTT、Verify Cube bridge 等 AIC 侧小批量原语。
 */
#pragma once
#include <stdint.h>
// Exact FP16 products and FP32 accumulators. One digit is for bounded small
// coefficients; two (ML-KEM) or four (ML-DSA) balanced digits cover all residues.
// layout: 0=dense, 1=DSA s1, 2=DSA product->INTT/round, 3=KEM parity halves.
struct PqcCubeSmallTiling {
    uint32_t count, groups, tile, q, n, planes;
    uint32_t layout, columns;
    uint32_t digits, inverse, rows;
    // bit0: buffer digits; bit1: bulk row sum; bit2: reconstruct/Horner;
    // bit3: add S2 and Power2Round; bit4: producer already summed rows.
    uint32_t bufferDigits;
};
