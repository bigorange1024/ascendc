#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""生成 CKKS 自举实现专用推理图（Q→F→J→D）。

只覆盖 950 上的自举实现链，不引用 ML-KEM / ML-DSA 节点。
重跑：

    python3 ascend950-tests/test_fhe/scripts/gen_bootstrap_rg.py
"""
from __future__ import annotations

from pathlib import Path
from typing import Any

import yaml

ROOT = Path(__file__).resolve().parents[3]
OUT = ROOT / "ascend950-tests/test_fhe/docs/graphs/rg-fhe-ckks-bootstrap-950.yaml"

CONFIG: dict[str, Any] = {
    "required_fields": ["domain"],
    "id_prefix_by_kind": {
        "fact": "F",
        "inference": "J",
        "decision": "D",
        "question": "Q",
    },
    "domain_pattern": (
        "^(goals|contract|stage|arith|ntt|sync|reject|metric|deliver)$"
    ),
    "fact_provenance_values": ["observation", "measurement", "doc", "env-api"],
    "inference_derivation_values": ["deductive", "defeasible"],
    "decision_by_values": ["human", "agent"],
}


def F(
    id_: str,
    domain: str,
    title: str,
    statement: str,
    *,
    provenance: str = "doc",
    basis: str = "stated",
    evidence: str | None = None,
    deps: list[str] | None = None,
    status: str = "verified",
) -> dict[str, Any]:
    """事实节点：已写在任务书或 NiFHE 文档里的实现约束。"""
    node: dict[str, Any] = {
        "id": id_,
        "domain": domain,
        "kind": "fact",
        "title": title,
        "statement": statement,
        "deps": deps or [],
        "status": status,
        "provenance": provenance,
        "basis": basis,
    }
    if evidence:
        node["evidence"] = evidence
    return node


def J(
    id_: str,
    domain: str,
    title: str,
    statement: str,
    deps: list[str],
    *,
    derivation: str = "deductive",
    basis: str = "stated",
    status: str = "verified",
    targets: list[str] | None = None,
) -> dict[str, Any]:
    """推理节点：由事实推出的实现次序或门禁。targets 只指向 question，不算依赖。"""
    node: dict[str, Any] = {
        "id": id_,
        "domain": domain,
        "kind": "inference",
        "title": title,
        "statement": statement,
        "deps": deps,
        "status": status,
        "derivation": derivation,
        "basis": basis,
    }
    if targets:
        node["targets"] = targets
    return node


def D(
    id_: str,
    domain: str,
    title: str,
    statement: str,
    deps: list[str],
    *,
    by: str = "human",
    status: str = "active",
    targets: list[str] | None = None,
) -> dict[str, Any]:
    """决策节点：写码时必须遵守的拍板。targets 只指向 question，不算依赖。"""
    node: dict[str, Any] = {
        "id": id_,
        "domain": domain,
        "kind": "decision",
        "title": title,
        "statement": statement,
        "deps": deps,
        "status": status,
        "by": by,
    }
    if targets:
        node["targets"] = targets
    return node


def Q(
    id_: str,
    domain: str,
    title: str,
    statement: str,
    *,
    status: str = "open",
    answered_by: str | None = None,
    deps: list[str] | None = None,
) -> dict[str, Any]:
    """问题节点：已回答的排程问题，或仍堵住某一阶段的缺项。"""
    node: dict[str, Any] = {
        "id": id_,
        "domain": domain,
        "kind": "question",
        "title": title,
        "statement": statement,
        "deps": deps or [],
        "status": status,
    }
    if answered_by:
        node["answered_by"] = answered_by
    return node


def nodes() -> list[dict[str, Any]]:
    """自举实现链：契约 → 阶段 → 950 积木 → 禁止项 → 仍开放的缺项。"""
    task = "library/documents/昇腾NPU-CKKS自举任务书-20261126.txt"
    npu = "thirdparty/NiFHE-main/npu/README.md"
    boot = "thirdparty/NiFHE-main/python/nifhe/ckks/bootstrap.py"
    paper = "library/documents/NPUFHE-Ascend-CKKS-2026.pdf"
    return [
        Q(
            "Q-BOOT-IMPL",
            "goals",
            "950 上 CKKS 自举按什么次序实现？",
            "在 Ascend 950 上实现 CKKS-RNS 自举时，"
            "第一刀到完整 EvalBootstrap 的积木顺序是什么？评价标准是数学定义和论文口径。",
            status="answered",
            answered_by="D-IMPL-ORDER",
        ),
        Q(
            "Q-EXPORT-QP",
            "contract",
            "Q/P 素数与各阶段塔数导出了吗？",
            "FHE-NTT-07 核对论文 PDF 后仍缺：每条 q 与 p 的整数值和顺序、"
            "各 q 是否都在 (2^27, 2^28)、scale、各阶段保留塔数。"
            "论文同时写了两套计数（评估节 L=46、K=16、β=3；动机与消融节 L=40、K=14、β=3），"
            "未指定用哪一套之前不能填表。输出密文保留 22 个 Q 基 limb 只说明终点，不是整条塔。"
            "不从 GPU 参考程序、D 盘快照或 V100 实验导出这张表。"
            "NiFHE 的素数表和任务书的 55/60 bit 都不是这份列表。",
            status="open",
            deps=["F-PAPER-COUNTS"],
        ),
        Q(
            "Q-EXPORT-EVALMOD",
            "stage",
            "Chebyshev 系数与倍角次数导出了吗？",
            "FHE-NTT-07 后仍缺：自举 EvalMod 的 Chebyshev 系数、多项式次数、倍角次数、"
            "pre、post、correction、correctionFactor，以及旋转索引。"
            "ResNet-20 的 59 次 Chebyshev 是网络激活，不是自举 EvalMod。"
            "未导出前不得猜次数或替换逼近函数。",
            status="open",
            deps=["F-PAPER-COUNTS"],
        ),
        Q(
            "Q-950-LATENCY",
            "metric",
            "950 热态自举时延是多少？",
            "正确基线建立之后测量设备完成同步内的热态时延。"
            "希望快于论文 910B4 的约 0.95 s，保底接近这个时延和 10.24 bit。"
            "950 的向量核规模和 RegTensor 驻留用来争取更优的那一档。",
            status="open",
            deps=["D-IMPL-ORDER"],
        ),
        F(
            "F-PAPER-COUNTS",
            "contract",
            "论文给了计数和方案，没有给素数表或自举次数",
            "NPUFHE PDF：实现是 OpenFHE 1.5.1，模数是 28 bit 且 2N 整除 q-1，"
            "rescale 是双素数 d=2，自举沿用 Han–Ki。"
            "全槽自举在评估节写 N=65536、L=46、β=3、K=16，完成后两侧都剩 22 个 Q 基 limb；"
            "动机节和 Compact Shoup 消融写的是同一 N 下 L=40、K=14、β=3。"
            "正文没有 q/p 整数值、scale、各阶段塔数，也没有自举 EvalMod 的系数和倍角次数。"
            "表 1 的 Set-A 到 Set-F 最大 N=2^16，不是这条自举链。",
            evidence=paper,
            provenance="observation",
        ),
        F(
            "F-CKKS-RNS",
            "contract",
            "方案是 CKKS-RNS 自举",
            "方案是 CKKS-RNS 自举。不是 BFV/BGV，也不是 PQC。"
            "NiFHE 只供阅读，不作为评价标准。",
            evidence=task,
        ),
        F(
            "F-HIST-PARAMS",
            "contract",
            "历史参数不能当成已导出的模数链",
            "环 N=65536，复数槽 32768，ScalingModSize=55 bit，FirstModSize=60 bit，"
            "FIXEDMANUAL，SPARSE_TERNARY，HYBRID，dnum=4，level budget=[3,3]。"
            "budget 是线性变换层预算，不是固定 3 次旋转。"
            "该清单不能标为 128 位安全。depth 37 不是输入塔数。",
            evidence=task,
        ),
        F(
            "F-FLOW",
            "stage",
            "阶段顺序固定",
            "离线准备之后：ModRaise，CoeffsToSlots，实虚分离，EvalMod，"
            "实虚合并，SlotsToCoeffs，尺度与层级对齐，在线偏差修正，设备同步后再评分。",
            evidence=task,
        ),
        F(
            "F-MODRAISE",
            "stage",
            "ModRaise 提升密文而不是解密",
            "提升保持中心化代表与 RNS。不读私钥。提升后的整数倍留给后续近似约减。",
            evidence=boot,
        ),
        F(
            "F-EVALMOD-APPROX",
            "stage",
            "EvalMod 是近似周期约减",
            "对实虚两路分别做 Chebyshev（求值区间 [-1,1]）再做倍角。"
            "这不是精确取模。输入超出近似范围会产生系统误差。",
            evidence=task,
        ),
        F(
            "F-FULL-SLOTS",
            "stage",
            "本基线是全槽",
            "slots=N/2 走全槽分支。稀疏三元密钥不等于稀疏槽。"
            "FIXEDMANUAL 的因子 2 按源码 rescale，不自行补除 2。部分槽才有的旋转累加不要加到全槽基线。",
            evidence=task,
        ),
        F(
            "F-EXACT-MOD",
            "arith",
            "宽模数用精确整数模",
            "论文用 28 bit 余数，任务书的历史尺度更宽。两边都用精确整数模与 RNS。"
            "没有误差证明时不用低精度浮点代替取模。",
            evidence=task,
        ),
        F(
            "F-NTT-950",
            "ntt",
            "950 RegBase NTT 的几何",
            "N=65536：每 limb 高 6 级为 4 条 64×256 条带，低 10 级为 64 个 1024 点 UB tile。"
            "正逆各两次 launch，趟间用 stream 排序。局部蝶形用寄存器 gather/scatter。"
            "正变换条带用 radix-2；逆变换高条带为两趟 radix-8。"
            "模数低于 2^31 时 Montgomery 基为 2^32。",
            evidence=npu,
        ),
        F(
            "F-RNS-950",
            "ntt",
            "950 基转换写回形状",
            "常见素数带宽每 tile 128 个系数，Garner 留在 UB，基转换在寄存器累加。"
            "ModUp 按最终 Q/P 顺序写回。ModDown 把校正和乘 P 逆并进同一次写回。"
            "两 limb 的 scale 上，同一次 ModDown 做两次中心化 rescale。",
            evidence=npu,
        ),
        F(
            "F-BOOT-NTT",
            "ntt",
            "自举线性变换在 NTT 域累加",
            "950 自举使用 block BSGS，明文对角乘积在 NTT 域累加。"
            "Hoisted 旋转和密钥变换只用当前 Q 前缀和 P。",
            evidence=npu,
        ),
        F(
            "F-NO-FLOAT-FFT",
            "reject",
            "密态线性变换不是明文 FFT",
            "CoeffsToSlots / SlotsToCoeffs 复用参考的对角系数、分解和缩放。"
            "不能因为形状像 FFT 就改成浮点 FFT。",
            evidence=task,
        ),
        F(
            "F-NO-PQC-KERNEL",
            "reject",
            "PQC 小模数核不是 CKKS 模运算",
            "NTT 分块、驻留和搬运纪律可以借鉴。q=3329 一类 PQC 内核不能当作 55/60 bit 的实现。",
            evidence=task,
        ),
        F(
            "F-PIPE",
            "sync",
            "只阻塞消费 pipe",
            "拷入等 MTE2_V，写出等 V_MTE3。仍在飞的 store 若还有向量消费者，"
            "槽位同时交给 MTE3_MTE2 与 MTE3_V。vectorFence 默认空；"
            "NIFHE_STRICT_FENCES 只用于对照，不改变结果比特。",
            evidence=npu,
        ),
        F(
            "F-MATH-ORACLE",
            "metric",
            "评价标准是数学定义和论文口径",
            "NTT 写出的系数是 [0,q) 中的规范剩余，并且等于 R_q 上的数学 NTT。"
            "INTT 回到原系数。段内中间值可以不是规范剩余。"
            "自举用解密最大绝对误差的比特数。NiFHE 的 check.py、逐字代表和 launch 次数不作为通过线。"
            "FHE-NTT-01 已在 N=65536、q=134348801 上用独立 Host 对照核对："
            "四条向量往返一致，正变换端点在 [0,q)。"
            "该节点只在本自举图。FHE-NTT-01 的任务书把 graph 写成了复现图，以本节点为准。"
            "设备核尚未开始。",
            evidence=(
                f"{paper}；"
                "ascend950-tests/test_fhe/scripts/host_math_ntt_intt.py；"
                "ascend950-tests/test_fhe/ops/tasks/FHE-NTT-01/FEEDBACK.md"
            ),
        ),
        F(
            "F-METRIC-SPLIT",
            "metric",
            "热态与主机制备分开计时",
            "热态以设备完成同步为界。密钥生成、校准、预编码、输入克隆另报。"
            "stopAfterStage 插入的同步不计入优化后的互斥时间。"
            "论文在 910B4 上约 0.95 s 的 full-packing 自举单独列表。",
            evidence=f"{task}；{paper}",
        ),
        F(
            "F-PAPER-LATER",
            "deliver",
            "论文三件设计是效果目标",
            "Boundary-Optimized NTT、Compact Shoup、Cost-Aware Parallel Tiling "
            "是要在 950 上复现的优化。希望性能更好，保底接近论文的精度和时延。"
            "不是 910 Cube 源码的逐行移植。引用时写明平台。",
            evidence=paper,
        ),
        F(
            "F-NO-PAPER-SRC",
            "deliver",
            "论文未提供可克隆的实现",
            "arXiv:2611.29353 未给出仓库。公开检索只见到同作者的 AscendFHE 底层算子库，"
            "不是文中 OpenFHE 集成的 NPUFHE 系统。效果对照以论文第 4、5 节的方法与数字为准。",
            evidence=paper,
        ),
        F(
            "F-PAPER-BOOT",
            "metric",
            "论文自举口径是 910B4",
            "单卡 910B4、CANN 8.3、OpenFHE 1.5.1、N=65536、full packing、真实评估密钥："
            "自举 0.95 s，解密精度 10.24 bit，输出保留 22 个 Q limb。"
            "配置 L=46、β=3、K=16，Han–Ki 自举，双素数 rescale（d=2），Vector 侧 28 bit 余数。"
            "这些数字是 910B4 的测量。950 希望时延更好，保底接近这组精度和时延。",
            evidence=paper,
        ),
        F(
            "F-BO-NTT",
            "ntt",
            "BO-NTT 的三处优化",
            "非对称分解：第一轴再拆成两段小矩阵，第二轴保持一次矩阵变换以免重排。"
            "轴内用六位 radix-128 有界中间表示，不做模恢复；轴内旋转因子编进下一段矩阵常数；"
            "只在两轴端点做两级折叠模恢复（S=s_lo+2^28 s_hi）。"
            "论文实现走 Cube INT8 累加，28 bit 模数。",
            evidence=paper,
        ),
        F(
            "F-COMPACT-SHOUP",
            "arith",
            "Compact Shoup 只存商",
            "评估密钥每系数从 (a,s) 8 字节改为只存 s=floor(a*2^28/q) 的 4 字节。"
            "在 UB 里恢复 a=s-floor(s*δ/2^28)，δ=2^28-q，并与 Shoup 乘加融合，不把 a 写回 GM。"
            "β≤3 时延迟约减，累加不超过 2^31。",
            evidence=paper,
        ),
        F(
            "F-CAPT",
            "ntt",
            "CAPT 只切开尾波",
            "整 limb 任务保留满波，只把不满的尾任务按输出列切成合法 tile。"
            "论文在 N=65536、L=41、910B4 上把 NTT 调用从 1.52 ms 降到 g=16 的 1.13 ms。"
            "工人数按 910B4 的 Vector 核计，不能原样套到 950 的 56 或 64 个 AIV。",
            evidence=paper,
        ),
        F(
            "F-950-REGTENSOR",
            "ntt",
            "950 热路径必须用 RegTensor",
            "实验直接上 950PR。RegBase 的 32×32 加宽乘和寄存器 gather/scatter 是必用优化，"
            "不把论文的 Cube INT8 矩阵 NTT 当作 950 主路径。",
            evidence="用户 2026-12-15：直接上 950，RegTensor 必须考虑",
            provenance="doc",
            basis="stated",
        ),
        F(
            "F-REGTENSOR-CONTRACT",
            "ntt",
            "950 上 RegTensor 的硬约束",
            "cannbot-knowledge 平台 ID 是 950。RegTensor 宽 256 字节，数量上限 32，"
            "寿命只在单个 VF 内，超出则落到预留 UB。uint32 一条寄存器 64 lane；"
            "64 位用 RegTraitNumTwo，低 32 位与高 32 位分放两个寄存器。"
            "VF 内用 LoadAlign/StoreAlign；DataCopy 留在 VF 外。"
            "不要把 RegTensor 当可动态下标的数组。跨 tile 的状态回 UB。",
            evidence="knowledge/ops/ascendc/apis/.../reg_tensor.md 与 vec_950 驻留卡、数组化边界卡",
            provenance="doc",
            basis="stated",
        ),
        F(
            "F-CRYPTO-NTT-NOT-BASE",
            "reject",
            "cann/crypto 的 NTT 不作 950 自举底子",
            "cann/crypto 的 NTT 编的是 dav-2201（910B / 910_93）。"
            "Host 允许多项式长度到 65536，但每一相 kernel N 必须不超过 256；"
            "更大的长度只是 256 点矩阵的 four-step。RNS 通道最多 16，模数小于 2^28。"
            "这不是 950 上一条 65536 点的 RegTensor NTT，不把这份核扩维或搬进 test_fhe。",
            evidence="thirdparty/crypto-master/src/math/ntt/op_host/ntt_tiling.cpp SetKernelShape",
            provenance="doc",
            basis="stated",
        ),
        J(
            "J-SUBSTRATE",
            "arith",
            "自举热路径的底座是精确模、NTT 和基转换",
            "没有精确整数模、950 NTT 几何和 ModUp/ModDown，就无法核对 ModRaise 之后的密文状态。",
            ["F-EXACT-MOD", "F-NTT-950", "F-RNS-950", "F-NO-PQC-KERNEL"],
        ),
        J(
            "J-STAGE-ORDER",
            "stage",
            "线性变换夹住 EvalMod",
            "ModRaise 之后先 CoeffsToSlots，再 EvalMod，再 SlotsToCoeffs。"
            "线性变换必须沿用对角密文乘，不能换成明文 FFT。",
            ["F-FLOW", "F-MODRAISE", "F-EVALMOD-APPROX", "F-NO-FLOAT-FFT", "F-BOOT-NTT"],
        ),
        J(
            "J-FULL-SLOT-BRANCH",
            "stage",
            "实现落在全槽分支",
            "N/2 个复数槽走全槽实虚分离与合并。不要误用 sparse 约减，也不要给全槽基线加部分槽的旋转累加。",
            ["F-FULL-SLOTS", "F-HIST-PARAMS"],
        ),
        J(
            "J-GATE",
            "metric",
            "上一阶段对上数学定义才进入下一阶段",
            "每一步先与数学 NTT 或论文给出的误差定义核对，再接线。不与 NiFHE 的输出逐字对齐。",
            ["F-MATH-ORACLE", "J-STAGE-ORDER", "F-PIPE"],
        ),
        J(
            "J-EVALMOD-BLOCKED",
            "stage",
            "EvalMod 在系数导出前不能写死",
            "近似约减的次数与系数不在已核实的历史参数里。图上不填猜测次数；"
            "开放问题 Q-EXPORT-EVALMOD 未关闭前，这一步保持未证。",
            ["F-EVALMOD-APPROX"],
            derivation="defeasible",
            status="unverified",
            targets=["Q-EXPORT-EVALMOD"],
        ),
        J(
            "J-OPT-AFTER-BASELINE",
            "deliver",
            "先对上数学定义，再记时延",
            "论文三件事在 950 上要做。NTT 端点先等于数学定义中的规范剩余，自举精度先进入约 10.24 bit。"
            "然后用多核和寄存器驻留争取热态优于 0.95 s、NTT 尾波优于 1.13 ms；保底是接近这组数字。",
            ["F-PAPER-LATER", "F-PAPER-BOOT", "F-METRIC-SPLIT", "J-GATE", "F-NO-PAPER-SRC"],
            derivation="defeasible",
        ),
        J(
            "J-REGTENSOR-RECAST",
            "ntt",
            "BO-NTT 在 950 上改写成寄存器边界",
            "论文的有界中间数、旋转因子并进下一段常数、只在边界做模恢复，"
            "落到 950 时用 RegTensor 蝶形和条带/tile 边界，而不是 Cube 七位数字矩阵乘，"
            "也不从 cann/crypto 的 910 four-step 核扩维。"
            "寄存器寿命只在单个 VF 内；跨 tile 的中间结果回 UB。",
            ["F-BO-NTT", "F-950-REGTENSOR", "F-NTT-950", "F-REGTENSOR-CONTRACT", "F-CRYPTO-NTT-NOT-BASE"],
        ),
        D(
            "D-IMPL-ORDER",
            "deliver",
            "五步实现，资料只认本子项目图",
            "1 精确模加模乘、NTT/INTT 与 RNS；2 基转换、rescale、重线性化、旋转与密钥切换；"
            "3 双向线性变换；4 Chebyshev 与倍角；5 串成完整自举并做输出对齐。"
            "写码与排错先读 test_fhe/docs/kb 与本图。",
            ["J-SUBSTRATE", "J-STAGE-ORDER", "J-FULL-SLOT-BRANCH", "J-GATE", "J-REGTENSOR-RECAST"],
            by="human",
            status="active",
        ),
        D(
            "D-HOLD-EVALMOD",
            "stage",
            "第 4 步等待导出，不猜多项式",
            "Chebyshev 次数或倍角次数未导出前，不写进内核常量。",
            ["J-EVALMOD-BLOCKED"],
            by="agent",
            status="active",
            targets=["Q-EXPORT-EVALMOD"],
        ),
        D(
            "D-HOLD-QP",
            "contract",
            "未导出 Q/P 前不宣称模数链一致",
            "可以先搭 NTT/RNS 测试架，但不能把 55/60 两个比特数当成已对齐的素数表。",
            ["F-HIST-PARAMS", "J-SUBSTRATE"],
            by="agent",
            status="active",
            targets=["Q-EXPORT-QP"],
        ),
        D(
            "D-950-ONLY",
            "deliver",
            "只做 950，不取 GPU 参考",
            "2026-12-17 用户拍板：本实验只做 Ascend 950 上的 CKKS 开发。"
            "GPU 快照、V100 的 224 ms、D 盘上的 native_probe 与 diagnostic 报告不作为参数来源，也不作为通过线。"
            "Q/P 与 EvalMod 不从 GPU 程序导出。",
            ["F-PAPER-COUNTS", "F-HIST-PARAMS"],
            by="human",
            status="active",
        ),
        D(
            "D-AB-AFTER",
            "metric",
            "正确基线之后才动 950 优化开关",
            "关闭 RegBase NTT/RNS、rescale 配对、BSGS 或 NTT 域累加时使用成对的 NIFHE_950_*，"
            "并同时记录 launch 次数、NTT、key-switch、自举时延、峰值内存和 CPU 误差。",
            ["J-OPT-AFTER-BASELINE"],
            by="agent",
            status="active",
            targets=["Q-950-LATENCY"],
        ),
    ]


def check(doc: dict[str, Any]) -> None:
    """检查前缀、domain、依赖是否闭合。不替代 reasoning-graph-skill 的 rg_validate。"""
    import re

    prefixes = doc["config"]["id_prefix_by_kind"]
    domain_re = re.compile(doc["config"]["domain_pattern"])
    ids = [n["id"] for n in doc["nodes"]]
    if len(ids) != len(set(ids)):
        raise SystemExit("重复 id")
    known = set(ids)
    for node in doc["nodes"]:
        kind = node["kind"]
        if not node["id"].startswith(prefixes[kind] + "-"):
            raise SystemExit(f"前缀不符: {node['id']}")
        if not domain_re.match(node["domain"]):
            raise SystemExit(f"domain 不符: {node['id']} {node['domain']}")
        for dep in node.get("deps") or []:
            if dep not in known:
                raise SystemExit(f"{node['id']} 依赖缺失: {dep}")
        if kind == "fact" and node.get("provenance") not in doc["config"]["fact_provenance_values"]:
            raise SystemExit(f"provenance 不符: {node['id']}")
        if kind == "inference" and node.get("derivation") not in doc["config"]["inference_derivation_values"]:
            raise SystemExit(f"derivation 不符: {node['id']}")
        if kind == "decision" and node.get("by") not in doc["config"]["decision_by_values"]:
            raise SystemExit(f"by 不符: {node['id']}")


def main() -> None:
    doc = {
        "version": 1,
        "title": "Ascend950 · CKKS 自举实现 · 推理图",
        "updated": "2026-12-17",
        "review": {
            "last_reviewed": "2026-12-17",
            "note": (
                "自举实现专用。由 gen_bootstrap_rg.py 生成。"
                "开放问题是 Q/P 导出、EvalMod 系数导出、950 热态时延。"
                "不含 PQC 算子节点。"
            ),
        },
        "config": CONFIG,
        "changelog": [
            {
                "date": "2026-12-15",
                "change": "初版：950 CKKS 自举实现图。开放问题不作为依赖前提。",
            },
            {
                "date": "2026-12-15",
                "change": "补入论文三件优化，并决定 950 热路径使用 RegTensor 而不是 Cube 矩阵 NTT。",
            },
            {
                "date": "2026-12-15",
                "change": "用 cannbot-knowledge 的 950 RegTensor 卡补上寄存器宽度、数量和 VF 寿命约束。",
            },
            {
                "date": "2026-12-15",
                "change": "记下 cann/crypto NTT 只作参考：单相核不超过 256，不是 950 的 65536 点实现。",
            },
            {
                "date": "2026-12-15",
                "change": "评价标准改为数学 NTT 与论文误差定义。NiFHE 只供阅读。",
            },
            {
                "date": "2026-12-15",
                "change": "F-MATH-ORACLE 记下 q=134348801 的 Host 对照往返。该节点只在自举图。",
            },
            {
                "date": "2026-12-17",
                "change": "目标改为希望自举性能优于 910B4，保底接近论文的精度和时延。",
            },
            {
                "date": "2026-12-17",
                "change": "FHE-NTT-07：F-PAPER-COUNTS 记下论文只有计数。Q-EXPORT-QP 与 Q-EXPORT-EVALMOD 仍开放。",
            },
            {
                "date": "2026-12-17",
                "change": "D-950-ONLY：不使用 GPU 参考材料。素数表与 EvalMod 不从 GPU 程序导出。",
            },
        ],
        "nodes": nodes(),
    }
    check(doc)
    OUT.parent.mkdir(parents=True, exist_ok=True)
    header = (
        "# 生成：python3 ascend950-tests/test_fhe/scripts/gen_bootstrap_rg.py\n"
        "# 用途：950 上 CKKS 自举实现的 Q→F→J→D。不要手改；改生成器后重跑。\n"
    )
    body = yaml.safe_dump(
        doc,
        allow_unicode=True,
        sort_keys=False,
        width=88,
    )
    OUT.write_text(header + body, encoding="utf-8")
    print(f"OK: {OUT} nodes={len(doc['nodes'])}")


if __name__ == "__main__":
    main()
