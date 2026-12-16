#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""阶段 1 的 Host 数学 NTT/INTT 对照程序。

本文件在流水线中的位置：
    只提供环 R_q = Z_q[X]/(X^N+1) 上的数学定义，供以后的
    RegTensor 设备核做端点对照。本刀不写设备核，不读 NiFHE，不读 cann/crypto。

对齐的规格：
    - 任务书 ascend950-tests/test_fhe/ops/tasks/FHE-NTT-01/TASK.md
    - docs/plans/950-自举实验计划.md 的「评价标准」与「阶段 1」
    - docs/plans/950-自举工作模式.md：编码侧把对照放在 scripts/

与 golden 的关系：
    本程序自己就是对照。正变换的定义是在 2N 次本原单位根的奇数幂上求值；
    逆变换回到原系数。验收看本程序的退出码和日志，不另放 bin。

锁定参数（任务书，不得在本文件里改掉来“跑通”）：
    N = 65536
    q 缺省 134348801；环境变量 FHE_Q 可换成另一条满足同样条件的素数
    系数代表区间 [0, q)
    N^{-1} 只在逆变换写出时乘，不折进蝶形旋转因子
    单位根仍从底数 2 往上找第一个。NTT 函数不另写一套。

随机向量的种子固定为 20261215（任务书日期）。生成器是
CPython random.Random 的 MT19937，序列由该种子决定。
"""

from __future__ import annotations

import os
import platform
import random
import sys
import time

# 多项式次数。环是 Z_q[X]/(X^N+1)，所以负循环卷积长度就是 N。
# 来源：FHE-NTT-01 锁定参数。
N = 65536


def modulus_from_env() -> int:
    """读取本次对照的模数。

    输入：环境变量 FHE_Q，十进制。未设置或空字符串时用 134348801。
    输出：q。后面的单位根搜索和 NTT 函数都用这个 Q，不另写变换。
    前置：调用方还要过 require_modulus()，这里只解析整数。
    """
    raw = os.environ.get("FHE_Q", "").strip()
    if raw == "":
        return 134348801
    try:
        return int(raw, 10)
    except ValueError as exc:
        raise RuntimeError(f"FHE_Q={raw!r} 不是十进制整数") from exc


# 28 bit 素数。缺省来自 FHE-NTT-01。FHE_Q 覆盖时仍须满足
# 2^27 < q < 2^28，并且 2N | (q-1)，2N = 131072。
Q = modulus_from_env()

# 随机系数向量的固定种子。来源：任务书要求固定种子；取值用任务日期。
RANDOM_SEED = 20261215

# 第二条向量里 floor(q/2) 所在的系数下标。
# 任务书只要求「一个位置」，没有锁定下标。这里放在常数项：
# 谱的每个点都等于 floor(q/2)，用来全长核对端点。
HALF_INDEX = 0

# 第三条向量里 q-1 所在的系数下标。
# 同样未锁定下标。放在 X 的一次项：谱是 (q-1)·ψ^{2i+1}，
# 全长核对能抓住位逆序或单位根次数写错。
Q_MINUS_ONE_INDEX = 1

# 随机向量不做 O(N^2) 全长直接求和。这些自然序下标覆盖 0、
# 相邻小下标、2 的幂附近、以及 N-1，用来抽查「奇数幂求值」。
SAMPLE_INDICES = (
    0,
    1,
    2,
    3,
    4,
    5,
    7,
    8,
    17,
    64,
    100,
    1000,
    1023,
    1024,
    4095,
    4096,
    12345,
    16384,
    32767,
    32768,
    40000,
    54321,
    60000,
    65535,
)


def is_prime(n: int) -> bool:
    """试除法判断 n 是否为素数。

    输入：整数 n。本程序把它用在当前 Q 上。
    输出：n 为素数时 True。
    前置：q < 2^28，sqrt(q) 约 11591，奇数试除可以当场做完。
    这里不用概率素性测试，避免“可能是素数”留在对照程序里。
    """
    if n < 2:
        return False
    if n % 2 == 0:
        return n == 2
    # d 走奇数。d*d 超过 n 时，更小的素因子已经试过。
    d = 3
    while d * d <= n:
        if n % d == 0:
            return False
        d += 2
    return True


def bit_reverse_table(n: int) -> list[int]:
    """长度 n 的位逆序表。rev[j] 是 j 的 log2(n) 位翻转。

    输入：n，必须是 2 的幂。
    输出：长度为 n 的整数表。下标 j 的自然序系数放到工作区下标 rev[j]。
    前置：n == N。按时间抽取的循环 NTT 要求输入先做这次换位，输出才是自然序。
    """
    bits = n.bit_length() - 1
    rev = [0] * n
    # i 是自然序下标。逐位把 i 的低位送到 r 的高位，得到位逆序。
    for i in range(n):
        r = 0
        x = i
        for _ in range(bits):
            r = (r << 1) | (x & 1)
            x >>= 1
        rev[i] = r
    return rev


def require_modulus() -> None:
    """核对锁定的 q 能支撑长度为 N 的负循环 NTT。

    不通过就抛 RuntimeError。调用方把它当成对照程序失败，而不是改 N 或改 q。
    """
    if not (2**27 < Q < 2**28):
        raise RuntimeError(f"q={Q} 不在 (2^27, 2^28) 内")
    if N <= 0 or (N & (N - 1)) != 0:
        raise RuntimeError(f"N={N} 不是 2 的幂")
    # 2N 次单位根存在的群条件：乘法群阶 q-1 被 2N 整除。
    if (Q - 1) % (2 * N) != 0:
        raise RuntimeError(f"2N={2 * N} 不整除 q-1={Q - 1}")
    if not is_prime(Q):
        raise RuntimeError(f"q={Q} 不是素数，N 在模 q 下不一定可逆")


def primitive_2n_root() -> tuple[int, int]:
    """寻找阶恰好为 2N 的本原单位根 ψ。

    输出：(底数, ψ)。ψ = 底数^{(q-1)/(2N)} (mod q)。
    前置：require_modulus() 已通过。

    q 为素数且 2N | (q-1) 时，这个幂自动满足 ψ^{2N} ≡ 1。
    2N 是 2 的幂，因此阶恰好是 2N 当且仅当 ψ^N ≡ -1 (mod q)。
    底数从 2 往上试，取第一个满足条件的，所以每次运行是同一个根。
    """
    exponent = (Q - 1) // (2 * N)
    base = 2
    while base < Q:
        psi = pow(base, exponent, Q)
        # ψ^N ≡ -1。-1 在 [0,q) 里写成 q-1。
        if pow(psi, N, Q) == Q - 1:
            if pow(psi, 2 * N, Q) != 1:
                raise RuntimeError("ψ^{2N} 不是 1，单位根构造失败")
            return base, psi
        base += 1
    raise RuntimeError("未找到 2N 次本原单位根")


def cyclic_ntt_natural(a: list[int], omega: int) -> list[int]:
    """长度 N 的循环 NTT，结果放在自然序下标上。

    作用：B_k = Σ_{j=0}^{N-1} b_j · ω^{jk} (mod q)。
    输入：
        a — 长度 N 的工作区，里面已经按位逆序放过 b_j。元素在整数上，
            进入蝶形前由调用方折进 [0,q)。本函数就地覆盖 a。
        omega — 本原 N 次单位根。正变换传入 ψ^2，逆变换传入 ψ^{-2}。
    输出：同一个列表。下标 k 是自然序频率。
    前置：len(a) == N，N 为 2 的幂，omega^N ≡ 1 (mod q)。

    这里不乘 N^{-1}。逆变换的 N^{-1} 留到 negacyclic_inverse 写出系数时。
    """
    n = N
    # length 是当前合并的块长，从 2 点蝶形长到整段 N。
    length = 2
    while length <= n:
        half = length // 2
        # 本级主旋转因子是 ω^{N/length}，它的阶是 length。
        # 块内第 j 个蝶形再乘它的 j 次幂。
        w_len = pow(omega, n // length, Q)
        # start 是每个块的起点，块与块之间互不重叠。
        start = 0
        while start < n:
            w = 1
            # j 走块的前半。后半下标是 start+j+half，两点相距 half。
            for j in range(half):
                u = a[start + j]
                v = a[start + j + half] * w % Q
                # 和与差都折回 [0,q)。Python 的 % 对负数也给出非负剩余。
                a[start + j] = (u + v) % Q
                a[start + j + half] = (u - v) % Q
                w = w * w_len % Q
            start += length
        length *= 2
    return a


# 以下常数在导入时算好。失败说明锁定参数本身不支撑这条数学定义。
require_modulus()
PSI_BASE, PSI = primitive_2n_root()
# ω = ψ^2，阶为 N，供循环 NTT 使用。
OMEGA = pow(PSI, 2, Q)
OMEGA_INV = pow(OMEGA, -1, Q)
PSI_INV = pow(PSI, -1, Q)
# N 在模 q 下的逆元。只在逆变换写出时使用。
N_INV = pow(N, -1, Q)
REV = bit_reverse_table(N)


def negacyclic_forward(coeffs: list[int]) -> list[int]:
    """负循环正变换：在 ψ 的奇数幂上求值。

    作用：输出 y，y_i = Σ_{j=0}^{N-1} a_j · ψ^{(2i+1) j} (mod q)。
    输入：coeffs — 长度 N 的系数，每个值在 [0,q)。不修改入参。
    输出：长度 N 的列表，自然序，每个值在 [0,q)。
    前置：len(coeffs) == N；ψ 的阶是 2N。

    做法：先把 a_j 乘上 ψ^j 得到 b_j，再对 b 做以 ω=ψ^2 为根的循环 NTT。
    展开后 B_i = Σ_j a_j ψ^{j(2i+1)}，就是奇数幂求值。
    位逆序发生在送进循环 NTT 之前，所以返回值的下标 i 就是求值点 ψ^{2i+1}。
    """
    # twisted[rev[j]] = a_j · ψ^j。power 沿 j 递增，避免每个 j 单独做大指数幂。
    twisted = [0] * N
    power = 1
    for j in range(N):
        twisted[REV[j]] = coeffs[j] * power % Q
        power = power * PSI % Q
    return cyclic_ntt_natural(twisted, OMEGA)


def negacyclic_inverse(evals: list[int]) -> list[int]:
    """负循环逆变换：从奇数幂上的值回到系数。

    作用：输出 a，使正变换再逆变换后与原系数逐项相同，且 a_j 在 [0,q)。
    输入：evals — 长度 N 的求值向量，自然序。不修改入参。
    输出：长度 N 的系数，每个值在 [0,q)。
    前置：len(evals) == N。

    蝶形阶段只用 ω^{-1} = ψ^{-2}，算出未缩放的和
        s_j = Σ_i y_i · ω^{-ij}。
    写出时才乘 N^{-1}，并乘回 ψ^{-j}：
        a_j = N^{-1} · ψ^{-j} · s_j (mod q)。
    背景：任务书锁定「N^{-1} 乘在逆变换写出时」。
    未采用：把 N^{-1} 折进某一层蝶形的旋转因子。
    """
    # 逆循环 NTT 同样要求输入位逆序、输出自然序。
    work = [0] * N
    for i in range(N):
        work[REV[i]] = evals[i]
    cyclic_ntt_natural(work, OMEGA_INV)

    out = [0] * N
    # psi_inv_pow 是 ψ^{-j}，随 j 从 0 走到 N-1。
    psi_inv_pow = 1
    for j in range(N):
        # work[j] 仍是未乘 N^{-1} 的和。下面两步才是写出。
        scaled = work[j] * N_INV % Q
        out[j] = scaled * psi_inv_pow % Q
        psi_inv_pow = psi_inv_pow * PSI_INV % Q
    return out


def monomial_evaluations(index: int, coeff: int) -> list[int]:
    """单项式 coeff·X^{index} 在 ψ^{2i+1} 上的全部值。

    输入：index 是唯一非零系数的下标，coeff 在 [0,q)。
    输出：长度 N 的列表，第 i 项是 coeff · ψ^{(2i+1)·index} (mod q)。
    这是正变换定义在单项式上的直接展开，不经过蝶形，用来全长核对。
    """
    out = [0] * N
    if coeff == 0:
        return out
    # i=0 时因子是 ψ^{index}。i 每增加 1，因子再乘 ψ^{2·index}。
    step = pow(PSI, 2 * index, Q)
    acc = pow(PSI, index, Q)
    for i in range(N):
        out[i] = coeff * acc % Q
        acc = acc * step % Q
    return out


def direct_evaluation_at(coeffs: list[int], index: int) -> int:
    """按定义计算一个求值点，不经过蝶形。

    输入：coeffs 长度 N；index 是自然序频率下标，0 ≤ index < N。
    输出：Σ_j coeffs[j] · ψ^{(2·index+1)·j} (mod q)，落在 [0,q)。
    前置：coeffs 的值在 [0,q)。

    power 是 ψ^{(2·index+1)·j}，随 j 递增。每个 j 做一次乘加，避免 O(N) 次大指数幂。
    """
    w = pow(PSI, 2 * index + 1, Q)
    total = 0
    power = 1
    for j in range(N):
        total = (total + coeffs[j] * power) % Q
        power = power * w % Q
    return total


def in_unit_interval(values: list[int]) -> bool:
    """每个值都在 [0, q) 时返回 True。端点规范剩余用这个判断。"""
    for value in values:
        if value < 0 or value >= Q:
            return False
    return True


def first_mismatches(
    left: list[int], right: list[int], limit: int = 5
) -> tuple[int, list[tuple[int, int, int]]]:
    """逐下标比较两个长度相同的向量。

    返回：(不相等的个数, 前若干个 (下标, left, right))。
    下标就是系数或频率的自然序位置。
    """
    count = 0
    preview: list[tuple[int, int, int]] = []
    for i, (lhs, rhs) in enumerate(zip(left, right)):
        if lhs != rhs:
            count += 1
            if len(preview) < limit:
                preview.append((i, lhs, rhs))
    return count, preview


def definition_mismatches(
    coeffs: list[int], transformed: list[int], kind: str
) -> tuple[int, int, list[tuple[int, int, int]]]:
    """核对正变换输出是否等于奇数幂求值。

    kind:
        zero — 全零多项式，N 个点都必须是 0。
        monomial — 只有一个非零系数，用单项式公式全长核对。
        sample — 随机系数，只核对 SAMPLE_INDICES。
    返回：(已核对的点数, 不一致个数, 前若干个差异)。
    """
    if kind == "zero":
        expected = [0] * N
        count, preview = first_mismatches(transformed, expected)
        return N, count, preview
    if kind == "monomial":
        # 调用方保证 coeffs 里恰好一个位置非零；这里按实际位置展开定义。
        index = 0
        coeff = 0
        for j, value in enumerate(coeffs):
            if value != 0:
                index = j
                coeff = value
                break
        expected = monomial_evaluations(index, coeff)
        count, preview = first_mismatches(transformed, expected)
        return N, count, preview
    checked = 0
    count = 0
    preview: list[tuple[int, int, int]] = []
    # 每个抽查下标单独按定义求和，再和蝶形输出比。
    for index in SAMPLE_INDICES:
        expected = direct_evaluation_at(coeffs, index)
        checked += 1
        if transformed[index] != expected:
            count += 1
            if len(preview) < 5:
                preview.append((index, transformed[index], expected))
    return checked, count, preview


def verify_case(name: str, coeffs: list[int], kind: str) -> bool:
    """跑一条向量的正变换、定义核对和逆变换往返。

    输入：name 写入日志；coeffs 长度 N，值在 [0,q)；kind 见 definition_mismatches。
    输出：三条都通过时 True。日志里用「往返相同」标出成功的向量。
    """
    started = time.perf_counter()
    if len(coeffs) != N:
        print(f"[FAIL] 向量={name} 长度={len(coeffs)} 期望={N}")
        return False
    if not in_unit_interval(coeffs):
        print(f"[FAIL] 向量={name} 输入系数不在 [0,q)")
        return False

    transformed = negacyclic_forward(coeffs)
    recovered = negacyclic_inverse(transformed)
    forward_ok = in_unit_interval(transformed)
    inverse_ok = in_unit_interval(recovered)
    checked, def_bad, def_preview = definition_mismatches(coeffs, transformed, kind)
    inv_bad, inv_preview = first_mismatches(recovered, coeffs)
    elapsed = time.perf_counter() - started

    ok = forward_ok and inverse_ok and def_bad == 0 and inv_bad == 0
    if ok:
        # 这条日志是验收要看到的「该向量往返相同」。
        print(
            f"[PASS] 往返相同 向量={name} "
            f"正变换范围=[0,q) 定义核对={checked}/{checked} "
            f"逆变换不一致数=0 用时={elapsed:.3f}s"
        )
        return True

    print(
        f"[FAIL] 向量={name} 正变换落在[0,q)={forward_ok} "
        f"逆变换落在[0,q)={inverse_ok} "
        f"定义不一致={def_bad}/{checked} 逆变换不一致={inv_bad} "
        f"用时={elapsed:.3f}s"
    )
    if def_preview:
        print(f"    定义差异(下标, 正变换, 直接求值)={def_preview}")
    if inv_preview:
        print(f"    逆变换差异(下标, 逆变换, 原系数)={inv_preview}")
    return False


def make_cases() -> list[tuple[str, list[int], str]]:
    """构造任务书要求的四条系数向量。

    每条都是长度 N 的列表，元素在 [0,q)。
    返回 (名字, 系数, 定义核对方式)。
    """
    zeros = [0] * N

    one_half = [0] * N
    # floor(q/2)。整数除法就是任务书里的 ⌊q/2⌋。
    one_half[HALF_INDEX] = Q // 2

    one_q_minus_one = [0] * N
    one_q_minus_one[Q_MINUS_ONE_INDEX] = Q - 1

    # 局部随机源，不改 random 模块的全局状态。每个系数独立均匀取自 [0,q)。
    rng = random.Random(RANDOM_SEED)
    random_coeffs = [rng.randrange(Q) for _ in range(N)]

    return [
        ("all_zero", zeros, "zero"),
        ("one_half", one_half, "monomial"),
        ("one_q_minus_one", one_q_minus_one, "monomial"),
        ("random", random_coeffs, "sample"),
    ]


def main() -> int:
    """打印参数与四条向量的往返结果。全部通过时退出码 0。"""
    print(f"python={platform.python_version()}")
    print(
        f"参数 N={N} q={Q} 素数=是 "
        f"2^27<q<2^28=是 2N整除(q-1)=是"
    )
    print(
        f"2N次本原单位根 psi={PSI} 底数={PSI_BASE} "
        f"psi^N≡-1 psi^(2N)≡1 omega=psi^2={OMEGA}"
    )
    print(
        f"N^{{-1}}={N_INV} 乘在逆变换写出时；"
        f"蝶形只使用 omega 或 omega^{{-1}}，不乘 N^{{-1}}"
    )
    print(
        f"向量 one_half：下标 {HALF_INDEX} = {Q // 2}，其余 0；"
        f"向量 one_q_minus_one：下标 {Q_MINUS_ONE_INDEX} = {Q - 1}，其余 0；"
        f"向量 random：种子 {RANDOM_SEED}"
    )

    cases = make_cases()
    # 把随机向量的首尾系数打出来，方便以后对照同一种子是否还是这条向量。
    random_coeffs = cases[3][1]
    print(
        "random 首尾系数 "
        f"a[0]={random_coeffs[0]} a[1]={random_coeffs[1]} "
        f"a[{N - 1}]={random_coeffs[N - 1]}"
    )

    passed: list[str] = []
    failed: list[str] = []
    for name, coeffs, kind in cases:
        if verify_case(name, coeffs, kind):
            passed.append(name)
        else:
            failed.append(name)

    if not failed and passed == [name for name, _, _ in cases]:
        print("四条向量往返全部相同：" + " ".join(passed))
        return 0
    print(
        "四条向量未全部相同 "
        f"通过={passed} 失败={failed}"
    )
    return 1


if __name__ == "__main__":
    sys.exit(main())
