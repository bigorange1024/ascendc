/**
 * ML-KEM 矩阵×向量「一行」融合点积（NTT 域 basemul 累加）— AIV 寄存器 VF。
 *
 * 调用方：`mlkem_fast_operators.hpp::tryMatrixProduct`（PQC_MLKEM_FUSED_DOT）。
 * 语义：对固定行 `row`，计算
 *   out[i] = Σ_{col=0..k-1} BaseMul( A[row,col] , v[col] )
 * 其中 BaseMul 是 ML-KEM 在 NTT 域对系数对 (even,odd) 的二次扩域乘法：
 *   (a0 + a1·X)(b0 + b1·X) = (a0·b0 + a1·b1·ζ) + (a0·b1 + a1·b0)·X
 * ζ 来自 `roots`（已按系数对摆好的 NTT 根 / γ）。
 *
 * 布局约定（与 tiling / matrix 批核一致）：
 *   - 每个多项式 256 个 int32 系数，按 [0..127] even 与 [128..] 并不直接切半；
 *     本核用索引 i=2·t、j=2·t+1 交错取「一对」系数（与 basemul 的 (a0,a1) 对应）。
 *   - matrix 多项式按 row-major 或转置下标寻址：`transpose? (col*k+row) : (row*k+col)`。
 *   - vector 为长度 k 的多项式数组，每项 256 系数。
 *
 * 模板 Mode = PQC_MLKEM_BASE_REDUCTION：
 *   - 0：乘积/累加后走 MlKemDivideReg（精确商余，适合更宽中间值）
 *   - 其它：走 MlKemRemainderReg（只取模，更快）
 *   - 2：交叉项用 (a0+a1)(b0+b1)-a0b0-a1b1，少一次独立 Mul（Karatsuba 式）
 *
 * 数值范围：注释原意 — k≤4 时未约化和 < 8·q·q < 2^31，倒数估计最多偏低 1。
 * 仅 __NPU_ARCH__==3510（950）编译；约化原语见 mlkem_codec_vf.hpp / basemul_vf.hpp。
 */
#pragma once
#if defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510
namespace ascend_pqc {

// At k<=4 both unreduced sums are below 8*q*q < 2^31. The reciprocal
// quotient is low by at most one throughout this wider nonnegative interval.
template <uint32_t Mode = PQC_MLKEM_BASE_REDUCTION>
__simd_vf__ inline void MlKemMatrixDotVF(__ubuf__ int32_t* out,
                                         __ubuf__ int32_t* matrix,
                                         __ubuf__ int32_t* vector,
                                         __ubuf__ int32_t* roots,
                                         uint32_t k,
                                         uint32_t row,
                                         bool transpose) {
    using namespace AscendC::Reg;
    MaskReg m = CreateMask<int32_t>();

    // 外层：一次处理 64 个「系数对」中的半幅。
    // off∈{0,64} → 覆盖 128 对 = 256 系数；每拍 SIMD 宽 64 个 lane。
#pragma nounroll
    for (uint16_t off = 0; off < 128; off += 64) {
        // i/j：gather 索引。i = 2*(off..off+63) 取 even 位；j = i+1 取配对 odd 位。
        // a0/a1、b0/b1：矩阵元与向量元的 (even,odd) 系数。
        // r：对本批 even 下标的 ζ（Montgomery 化后的根）。
        // p0=a0·b0，p1=a1·b1；e 为偶部累加项，o 为奇部（交叉项）累加项。
        // se/so：对 k 列的 e/o 累加器；q/u 为约化临时（商/余数）。
        RegTensor<uint32_t> i, j;
        RegTensor<int32_t> a0, a1, b0, b1, r, p0, p1, t, u, e, o, se, so, q;

        // 构造 lane 局部下标：0..63 → 加上 off → 左移 1 位变成偶数系数下标。
        Arange((RegTensor<int32_t>&) i, int32_t(0));
        Adds(i, i, uint32_t(off), m);
        ShiftLefts(i, i, int16_t(1), m);
        Adds(j, i, 1U, m);

        // roots[off ..] 与 even 下标对齐；先 Montgomery 再收到规范代表 [0,q)。
        LoadAlign(r, roots + off);
        MlKemMontgomeryReg(r, m);
        MlKemCanonicalReg(r, m);

        Duplicate(se, 0);
        Duplicate(so, 0);

        // 内层：沿矩阵行（或转置后的列）累加 k 个 basemul 结果。
#pragma nounroll
        for (uint16_t col = 0; col < k; ++col) {
            // 多项式基址：256 系数/多项式。transpose 时按 A^T 取元。
            auto* a = matrix + (transpose ? (col * k + row) : (row * k + col)) * 256;
            auto* b = vector + col * 256;

            // 按 i/j gather，得到当前 64 对 (a0,a1)、(b0,b1)。
            Gather(a0, a, i, m);
            Gather(a1, a, j, m);
            Gather(b0, b, i, m);
            Gather(b1, b, j, m);

            // 对角乘积：p0=a0·b0，p1=a1·b1（尚未乘 ζ / 尚未约化）。
            Mul(p0, a0, b0, m);
            Mul(p1, a1, b1, m);

            // 先把 p1 收到模 q（Mode0 用精确除法，否则用 remainder）。
            // 随后 t = (a1·b1 mod q) · ζ，再 e = a0·b0 + t  → 偶部贡献。
            if constexpr (Mode == 0)
                MlKemDivideReg(q, u, p1, m);
            else
                MlKemRemainderReg(u, p1, m);
            Mul(t, u, r, m);
            Add(e, p0, t, m);
            Add(se, se, e, m);

            // 奇部：a0·b1 + a1·b0。Mode==2 时用 Karatsuba 少一次 Mul。
            if constexpr (Mode == 2) {
                Add(t, a0, a1, m);
                Add(o, b0, b1, m);
                Mul(o, o, t, m);
                Sub(o, o, p0, m);
                Sub(o, o, p1, m);
            } else {
                Mul(o, a0, b1, m);
                Mul(t, a1, b0, m);
                Add(o, o, t, m);
            }
            Add(so, so, o, m);
        }

        // 列累加结束后，将 se/so 一次性约化到 [0,q)，再按 i/j scatter 回 out。
        // out 与输入多项式同布局：偶数下标写 u，奇数下标写 e（此处复用 e 寄存器）。
        if constexpr (Mode == 0) {
            MlKemDivideReg(q, u, se, m);
            MlKemDivideReg(q, e, so, m);
        } else {
            MlKemRemainderReg(u, se, m);
            MlKemRemainderReg(e, so, m);
        }
        Scatter(out, u, i, m);
        Scatter(out, e, j, m);
    }
}

} // namespace ascend_pqc
#endif
