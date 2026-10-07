/** Host: B1Nz pack + binary IO for cube BAT. */
#pragma once
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>
#include "vendor/cube_ntt/ntt_tiling_data.h"

namespace {

size_t CeilDiv(size_t a, size_t b) { return (a + b - 1) / b; }

void PackSingleBatMatrixToB1Nz(
    const std::vector<int8_t>& src, size_t srcOffset, size_t n, std::vector<int8_t>& dst, size_t dstOffset)
{
    constexpr size_t kBlock = 32;
    constexpr size_t nBlock = 32;
    const size_t kBlockCount = CeilDiv(n, kBlock);
    const size_t nBlockCount = CeilDiv(n, nBlock);
    const size_t tileBytes = kBlock * nBlock;
    std::fill(dst.begin() + static_cast<std::ptrdiff_t>(dstOffset),
        dst.begin() + static_cast<std::ptrdiff_t>(dstOffset + n * n), static_cast<int8_t>(0));
    for (size_t nb = 0; nb < nBlockCount; ++nb) {
        for (size_t kb = 0; kb < kBlockCount; ++kb) {
            const size_t tileBase = dstOffset + (nb * kBlockCount + kb) * tileBytes;
            for (size_t kr = 0; kr < kBlock; ++kr) {
                const size_t srcRow = kb * kBlock + kr;
                if (srcRow >= n) break;
                for (size_t nc = 0; nc < nBlock; ++nc) {
                    const size_t srcCol = nb * nBlock + nc;
                    if (srcCol >= n) break;
                    dst[tileBase + kr * nBlock + nc] = src[srcOffset + srcRow * n + srcCol];
                }
            }
        }
    }
}

std::vector<int8_t> PrepackBatMatricesToB1Nz(const std::vector<int8_t>& raw, size_t n)
{
    const size_t perMatrixBytes = n * n;
    std::vector<int8_t> packed(raw.size(), 0);
    const size_t matrixCount = raw.size() / perMatrixBytes;
    for (size_t matIdx = 0; matIdx < matrixCount; ++matIdx) {
        const size_t offset = matIdx * perMatrixBytes;
        PackSingleBatMatrixToB1Nz(raw, offset, n, packed, offset);
    }
    return packed;
}

template <typename T>
bool ReadBinary(const std::string& path, std::vector<T>& out)
{
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file.is_open()) return false;
    const std::streamsize bytes = file.tellg();
    if (bytes < 0 || bytes % static_cast<std::streamsize>(sizeof(T)) != 0) return false;
    out.resize(static_cast<size_t>(bytes) / sizeof(T));
    file.seekg(0, std::ios::beg);
    return file.read(reinterpret_cast<char*>(out.data()), bytes).good();
}

} // namespace
