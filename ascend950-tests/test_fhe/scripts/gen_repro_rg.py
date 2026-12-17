#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""生成 950 上逼近 NPUFHE 的复现推理图。

与 rg-fhe-ckks-bootstrap-950.yaml 分工：那张图管自举积木次序；
本图管论文技术点如何落到现有 RegTensor NTT，以及第一批实验怎么验收。

重跑：

    python3 ascend950-tests/test_fhe/scripts/gen_repro_rg.py
"""
from __future__ import annotations

from pathlib import Path
from typing import Any

import yaml

ROOT = Path(__file__).resolve().parents[3]
OUT = ROOT / "ascend950-tests/test_fhe/docs/graphs/rg-fhe-paper-repro-950.yaml"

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
    paper = "library/documents/NPUFHE-Ascend-CKKS-2026.pdf"
    npu = "thirdparty/NiFHE-main/npu/README.md"
    know = "thirdparty/cannbot-knowledge"
    return [
        Q(
            "Q-REPRO-ORDER",
            "goals",
            "950 上怎样逼近论文 NTT 效果？",
            "论文的端点规范剩余、旋转因子并入和尾波切分，按什么实验顺序在 950 的 RegTensor NTT 上验证？",
            status="answered",
            answered_by="D-EXP-ORDER",
        ),
        Q(
            "Q-LAZY-VS-BIT",
            "ntt",
            "段内非规范剩余是否仍满足端点定义？",
            "论文允许段内只保持模 q 同余，端点恢复为 [0,q) 的规范剩余。"
            "FHE-NTT-03 在 950PR 上确认：64 lane 列蝶形的 Shoup 差 r 停在 [0,137445095]，"
            "和 s=u+r 与差 t=u+(2q-r) 在 StoreAlign 前各最多减两次 q。"
            "写出 GM 的值在 [0,q)，四条向量的正变换与 INTT 等于 Host 数学 NTT。"
            "NiFHE 每级约减得到的代表不参与这项判定。",
            status="answered",
            answered_by="D-HOLD-LAZY",
        ),
        Q(
            "Q-EXPORT-QP",
            "contract",
            "论文口径的 Q/P 导出了吗？",
            "FHE-NTT-07：论文给了两套计数，评估节 L=46、K=16、β=3，动机与消融节 L=40、K=14、β=3。"
            "两套都没有素数整数值、P 基位宽和 scale。未选定来源并导出前，单素数实验不能称为论文链。",
            status="open",
        ),
        Q(
            "Q-950-LATENCY",
            "metric",
            "950 上这条 NTT 的热态时延是多少？",
            "端点已经稳定。希望自举热态快于 910B4 的 0.95 s，NTT 尾波快于 1.13 ms。"
            "2026-12-17 把进程墙钟拆开：单条多项式的 NTT+INTT 热态 launch 约 350 µs，见 F-SYNC-US。"
            "约 7 s 的进程墙钟在 aclInit 和 aclFinalize。自举的 0.95 s 还没测，因为 Q/P 与 EvalMod 没列出。",
            status="open",
            deps=["D-EXP-ORDER", "F-SYNC-US"],
        ),
        F(
            "F-PAPER-INV",
            "arith",
            "论文要保住的是三个不变量",
            "BO-NTT：轴内用有界中间数，规范剩余只在轴端点恢复；轴内旋转因子编进下一段常数，轴间旋转因子保持显式。"
            "Compact Shoup：评估密钥只存商，每系数 4 字节，在使用点恢复并乘，不把系数写回全局内存；β≤3 时延迟约减。"
            "CAPT：满波保持整任务，只切尾波。前提是 2^27<q<2^28，B=2^28。",
            evidence=paper,
        ),
        F(
            "F-PAPER-BOOT",
            "metric",
            "自举效果形状",
            "全槽 N=65536、L=46、β=3、K=16、真实评估密钥、输出仍有 22 个 Q limb、解密精度约 10.24 bit。"
            "0.95 s 是一块 910B4 的端到端中位数。MNIST 与 ResNet 的秒数同样只属于该平台。",
            evidence=paper,
        ),
        F(
            "F-PAPER-NUMS",
            "metric",
            "910B4 的切分数字不能搬走",
            "L=41 时 NTT 调用从 1.52 ms 降到 g=16 的 1.13 ms，工人数对应 40 个 Vector。"
            "把全部整任务改成 tile 大约慢 32%。换 AIV 数之后要重测 g。",
            evidence=paper,
        ),
        F(
            "F-NIFHE-GEOM",
            "ntt",
            "950 NTT 的现成几何",
            "N=65536 时每个 limb 的高 6 级是 4 条 64×256 条带，低 10 级是 64 个 1024 点 tile。"
            "正反向各两次 launch，两趟之间用 stream 排序。"
            "局部 tile 与正变换条带在该文档里用 radix-2；逆变换高条带写成两趟 radix-8。"
            "这些是阅读材料里的一种拆法。对不上这套拆法或它的 CPU 输出，不算本实验失败。",
            evidence=npu,
        ),
        F(
            "F-EXISTING-TEST",
            "deliver",
            "NiFHE 自带全环测试只说明该库自己的门禁",
            "test_950_full_ring_ntt_matches_cpu 把结果与该库的 ctx.ntt 逐字比较，并检查 launch 次数。"
            "那是 NiFHE 的内部标准。本实验不把该比较或 launch 次数当作通过线。",
            evidence=npu,
        ),
        F(
            "F-REG-API",
            "ntt",
            "950 寄存器合同",
            "RegTensor 宽 256 字节，uint32 为 64 lane，数量上限 32，寿命只在单个 VF 内。"
            "同宽 Mul 装不下 28×28 的积，宽乘用 Mull，低 32 位与高 32 位分占两个 uint32 寄存器。"
            "寄存器加是 Add，不是 Adds。不要动态下标 RegTensor。"
            "VF 内避免运行期标量 if/switch。DataCopy 留在 VF 外，VF 内用 LoadAlign 与 StoreAlign。",
            evidence=know,
        ),
        F(
            "F-NO-MOD-CARD",
            "arith",
            "知识卡没有模约简步骤",
            "按平台 950 检索，模乘与宽乘这两个词零命中。Mull 只拆出乘积的高低半。"
            "Montgomery 或论文的两级折叠都要单独写出步骤并与数学剩余对照。"
            "不把 NiFHE 的 CPU 输出当作约简公式。",
            evidence=know,
        ),
        F(
            "F-SYNC",
            "sync",
            "950 上的同步点",
            "PIPE_V 到 PIPE_V 由硬件保证，PipeBarrier<PIPE_V> 在该平台是空操作。vectorFence 默认也是空的。"
            "仍在飞的 store 若还有第二个消费者，槽位要同时还给 MTE3_MTE2 和 MTE3_V。"
            "VF 内普通寄存器链不加屏障；只有同一 VF 里先写入本地 scratch 再读回时才用 LocalMemBar。",
            evidence=npu,
        ),
        F(
            "F-THREE-NUMS",
            "reject",
            "三套数字不能混用",
            "任务书是 55/60 bit、输出 21 个 Q 塔、绝对误差 0.01、时延目标 224 ms。"
            "论文是 28 bit 余数、输出 22 个 Q limb、约 10.24 bit、0.95 s。"
            "NiFHE 的 950 profile 是另一套 56 bit scale。三套都不互相替代；NiFHE 另外不作为评价标准。"
            "单素数实验使用自行列出的、满足 2^27<q<2^28 且 2N 整除 q-1 的素数。"
            "这条素数已锁定为 q=134348801、N=65536；Host 对照与往返结论在自举图 F-MATH-ORACLE，本图不另立同名节点。",
            evidence=paper,
        ),
        F(
            "F-LAZY-COL",
            "ntt",
            "列蝶形组的懒约减端点已对齐",
            "N=65536、q=134348801。ColButterflyVF 不把 Shoup 差 r 折进 [0,q)。"
            "s 与 t 小于 3q，写出前各折叠两次。GM 上的列中间值仍在 [0,q)，供下一级 Shoup 使用。"
            "远端 bash run.sh 墙钟 8.002s，all_zero、one_half、one_q_minus_one、random 都与 Host 相同。",
            provenance="measurement",
            evidence="ascend950-tests/test_fhe/ops/tasks/FHE-NTT-03/FEEDBACK.md",
        ),
        F(
            "F-FUSE-COL",
            "ntt",
            "列方向 length=2 与 length=4 的根已合并",
            "stage 0 里 start%4==2 的差，在写 GM 前乘 stage 1 表第 1 号根。"
            "stage 1 每一对改读 0 号槽（w=1）。stage>=2 仍按 pair 取根。"
            "点乘 ω^{k2·j1} 仍显式。正逆两趟各读自己的表。"
            "远端 bash run.sh 墙钟 8.041s，四条向量与 Host 相同，写出值在 [0,q)。",
            provenance="measurement",
            evidence="ascend950-tests/test_fhe/ops/tasks/FHE-NTT-04/FEEDBACK.md",
        ),
        F(
            "F-LAZY-ROW",
            "ntt",
            "行方向六级写出前折叠已对齐",
            "64 点行是另一方向。六级标量蝶形的 Shoup 差不先减 q，s=u+r 与 t=u+(2q-r) 在写回槽位前各最多减两次 q。"
            "不用 Gather。列融合没有改。远端 bash run.sh 墙钟 8.205s，四条向量与 Host 相同。",
            provenance="measurement",
            evidence="ascend950-tests/test_fhe/ops/tasks/FHE-NTT-05/FEEDBACK.md",
        ),
        F(
            "F-FOUR-PRIMES",
            "ntt",
            "四个 28 bit 素数的端点已对齐",
            "蝶形配对和折叠次数没变，q 改由 launch 传入。"
            "先跑 134348801 与 135135233，墙钟 14.646s。"
            "再加 136314881 与 138412033，四条合计 29.027s。"
            "每个素数的四条向量都等于该素数自己的 Host NTT，正变换在该素数的 [0,q)。"
            "缺省 run.sh 仍只跑 134348801。自举链没有开。",
            provenance="measurement",
            evidence="ascend950-tests/test_fhe/ops/tasks/FHE-NTT-06/FEEDBACK.md",
        ),
        F(
            "F-AIV28",
            "ntt",
            "28 个 AIV 切开后墙钟没有下降",
            "2026-12-17 这块 950PR 的 npu-smi Aicore Count 是 28。FHE-NTT-08 按这个数分核，阶段之间 SyncAll。"
            "蝶形、融合和行的标量六级都没改。四个素数的四条向量仍等于各自的 Host NTT。"
            "热态单素数约 7.4 s 到 7.6 s，四素数合计 29.829 s。单 AIV 时分别是约 7.2 s 和 29.027 s。"
            "编译后的第一次 launch 是 25.972 s，不当作稳态。"
            "这列秒数是整个 host 进程，不是核的计算时间，见 F-SYNC-US。",
            provenance="measurement",
            evidence="ascend950-tests/test_fhe/ops/tasks/FHE-NTT-08/FEEDBACK.md",
        ),
        F(
            "F-SYNC-US",
            "metric",
            "单条多项式的 NTT+INTT 热态约 350 微秒",
            "q=134348801，28 个 AIV。一次 launch 含正变换和逆变换。"
            "Host 在 launch 与 SynchronizeStream 之间计时：第一次 847.5 µs，随后三条 357.5、350.0、349.1 µs。"
            "四条向量仍等于 Host。同一进程的 setup 1.736 s，teardown 4.360 s，main 6.098 s，进程墙钟 7.011 s。"
            "约 7 s 不是核的计算。这个数已经小于论文 NTT 尾波的 1.13 ms。"
            "自举整段的 0.95 s 还没测。",
            provenance="measurement",
            evidence="ascend950-tests/test_fhe/ops/tasks/FHE-NTT-10/FEEDBACK.md",
        ),
        F(
            "F-CRYPTO-256",
            "reject",
            "cann/crypto 的 NTT 不是这条实验的模板",
            "该算子编给 dav-2201。Host 允许长度到 65536，但每一相 kernel N 不超过 256，大长度是 four-step。"
            "不把它扩成 950 上的 RegTensor NTT。",
            evidence="thirdparty/crypto-master/src/math/ntt/op_host/ntt_tiling.cpp",
        ),
        J(
            "J-CONGRUENT-NE-BIT",
            "ntt",
            "端点规范剩余才是通过线",
            "论文的段内中间数可以大于规范剩余。写出的端点必须落在 [0,q)，并且等于数学 NTT。"
            "INTT 必须回到原系数。与 NiFHE 某一次约减后的代表不同，不构成失败。",
            ["F-PAPER-INV", "F-NIFHE-GEOM"],
            derivation="defeasible",
            targets=["Q-LAZY-VS-BIT"],
        ),
        J(
            "J-MULL-IS-WIDEN",
            "arith",
            "28 bit 乘积走 Mull，约简写成数学剩余",
            "uint32 的同宽 Mul 不是 56 bit 积。宽乘用 Mull 的高低半。"
            "约简步骤知识卡没有覆盖。步骤写成数学剩余，并在写指令前核对头文件。",
            ["F-REG-API", "F-NO-MOD-CARD", "F-NIFHE-GEOM"],
        ),
        J(
            "J-VF-SPLIT",
            "sync",
            "热计算留在一次 VF 内",
            "条带或 tile 内部的蝶形留在具名寄存器里。跨 launch、跨 tile 的值经 UB 交接。"
            "同步事件留在外壳。只还一个 store 事件的竞态，小环和仿真上可能看不见。",
            ["F-REG-API", "F-SYNC", "F-NIFHE-GEOM"],
        ),
        J(
            "J-CAPT-LATER",
            "deliver",
            "尾波切分晚于数学 NTT",
            "g=16 与 40 个 Vector 是 910B4、L=41 的一例。950 的 AIV 数是 56 或 64，要在端点数学 NTT 稳定后按实际核数重测。"
            "不满波的时延跳变应收窄。按 950 的 AIV 数重切后，尾波希望低于 1.13 ms，保底接近它。",
            ["F-PAPER-NUMS", "F-NIFHE-GEOM"],
            derivation="defeasible",
        ),
        J(
            "J-ORDER",
            "stage",
            "先锁现有全环，再动约减点",
            "第一段用一条自行列出的 28 bit 素数做 N=65536 的 NTT 与 INTT，对照是数学定义。"
            "其后在寄存器驻留的蝶形组末做约减，再把下一级根乘进广播常数，再扩到另一方向，最后加少数独立素数。"
            "Compact Shoup、rescale、线性变换、EvalMod 和 CAPT 都在端点定义稳定之后，并且要等素数表按论文条件列明。",
            [
                "F-PAPER-INV",
                "F-NIFHE-GEOM",
                "F-EXISTING-TEST",
                "F-CRYPTO-256",
                "J-CONGRUENT-NE-BIT",
                "J-MULL-IS-WIDEN",
                "J-VF-SPLIT",
                "J-CAPT-LATER",
            ],
        ),
        D(
            "D-EXP-ORDER",
            "stage",
            "五段实验之后才碰自举",
            "阶段 1：一条 28 bit 素数、N=65536 的 RegTensor NTT 与 INTT。对照是独立的数学定义，不是 NiFHE。"
            "阶段 2：蝶形组内部不做规范剩余，只在写出 UB 时恢复到 [0,q)。"
            "阶段 3：下一级根乘进该组的广播常数。"
            "阶段 4：同一规则用于另一方向的高段。"
            "阶段 5：2 个和 4 个独立的 28 bit 素数，仍不做自举。"
            "通过线是端点规范剩余等于数学 NTT，INTT 回到原系数。时延只记录。",
            ["J-ORDER", "F-EXISTING-TEST", "F-THREE-NUMS"],
        ),
        D(
            "D-DEFER-QP",
            "contract",
            "论文链晚于单素数",
            "阶段 1 到 5 使用自行列出的 28 bit 素数，不称为 L=46 的论文链，也不采用 NiFHE 的素数表。"
            "Compact Shoup 的密钥体积、双素数 rescale 和约 10 bit 的自举精度，等按论文条件列出的 Q/P 与 EvalMod 次数齐备后再开。",
            ["F-THREE-NUMS", "F-PAPER-BOOT", "J-ORDER"],
            targets=["Q-EXPORT-QP"],
        ),
        D(
            "D-HOLD-LAZY",
            "ntt",
            "端点定义是唯一的 NTT 通过线",
            "阶段 2 的通过条件是写出的端点落在 [0,q) 且等于数学 NTT。"
            "与 NiFHE 逐字不同并不失败。端点不等于数学定义才失败。"
            "2026-12-16 列蝶形组已满足这条通过线，见 F-LAZY-COL。行方向还没改。",
            ["J-CONGRUENT-NE-BIT", "F-LAZY-COL"],
            targets=["Q-LAZY-VS-BIT"],
        ),
        D(
            "D-METRIC",
            "metric",
            "通过线与参照数字分开",
            "这五段的通过线是数学 NTT 的端点规范剩余，以及 INTT 回到原系数。"
            "完整自举希望热态优于 910B4 的 0.95 s、NTT 尾波优于 1.13 ms；"
            "保底是精度接近 10.24 bit，时延也接近这两个数。"
            "阶段 1–5 先锁端点。950 的核数与 RegTensor 用来争取更优的那一档。"
            "NiFHE 的逐字比较和 launch 次数不写入通过线。",
            ["F-PAPER-NUMS", "F-PAPER-BOOT", "J-ORDER"],
            targets=["Q-950-LATENCY"],
        ),
    ]


def check(doc: dict[str, Any]) -> None:
    import re

    ids = {node["id"] for node in doc["nodes"]}
    pat = re.compile(doc["config"]["domain_pattern"])
    for node in doc["nodes"]:
        if node["id"][0] != doc["config"]["id_prefix_by_kind"][node["kind"]]:
            raise SystemExit(f"前缀不符: {node['id']}")
        if not pat.match(node["domain"]):
            raise SystemExit(f"domain 不符: {node['id']}")
        for dep in node["deps"]:
            if dep not in ids:
                raise SystemExit(f"缺依赖 {node['id']} -> {dep}")
            kind = next(item["kind"] for item in doc["nodes"] if item["id"] == dep)
            if kind == "question":
                raise SystemExit(f"问题不能当依赖: {node['id']} -> {dep}")
        if node["kind"] == "question" and node["status"] == "answered" and "answered_by" not in node:
            raise SystemExit(f"已回答的问题缺 answered_by: {node['id']}")


def main() -> None:
    doc = {
        "version": 1,
        "title": "Ascend950 · 逼近 NPUFHE · 复现实验推理图",
        "updated": "2026-12-17",
        "review": {
            "last_reviewed": "2026-12-17",
            "note": (
                "论文三件优化如何落到现有 950 RegTensor NTT。"
                "阶段 1 到 5 已在 950PR 上对齐数学端点，含四个 28 bit 素数。"
                "单条多项式 NTT+INTT 的热态 launch 约 350 µs。约 7 s 是进程启停。"
                "仍开放的是论文 Q/P 与自举整段时延。未列 Q/P 之前不开自举。"
                "希望性能优于 910B4，保底接近 0.95 s 与 1.13 ms。NiFHE 不作为评价标准。",
                "由 gen_repro_rg.py 生成。"
            ),
        },
        "config": CONFIG,
        "changelog": [
            {
                "date": "2026-12-15",
                "change": "初版：五段单素数实验在前，论文链和尾波切分在后；懒约减不通过时不改黄金。",
            },
            {
                "date": "2026-12-15",
                "change": "通过线改为数学 NTT 的端点规范剩余。NiFHE 只供阅读，不作为评价标准。",
            },
            {
                "date": "2026-12-15",
                "change": "F-THREE-NUMS 指向自举图 F-MATH-ORACLE：单素数已锁定，本图不另立该节点。",
            },
            {
                "date": "2026-12-16",
                "change": "FHE-NTT-03：列蝶形组内 r 与写出前的 s、t 非规范，GM 仍在 [0,q)。四条向量与 Host 相同。Q-LAZY-VS-BIT 关闭。",
            },
            {
                "date": "2026-12-16",
                "change": "FHE-NTT-04：列方向 length=2 的部分差支路乘进 length=4 的根，length=4 改用 w=1。四条向量仍与 Host 相同。",
            },
            {
                "date": "2026-12-16",
                "change": "FHE-NTT-05：行方向六级在写槽前折叠。四条向量仍与 Host 相同。阶段 5 的多素数还没跑。",
            },
            {
                "date": "2026-12-16",
                "change": "FHE-NTT-06：2 个再 4 个 28 bit 素数，端点仍等于各自的 Host NTT。Q-EXPORT-QP 仍开放，自举未开。",
            },
            {
                "date": "2026-12-17",
                "change": "目标改为希望自举性能优于 910B4，保底接近论文的精度和时延。阶段 1–5 仍只锁端点。",
            },
            {
                "date": "2026-12-17",
                "change": "FHE-NTT-07：论文 PDF 没有素数表。Q-EXPORT-QP 仍开放，自举未开。",
            },
            {
                "date": "2026-12-17",
                "change": "用户拍板只做 950。GPU 快照和 V100 时延不作为参数来源或通过线。",
            },
            {
                "date": "2026-12-17",
                "change": "FHE-NTT-08：28 个 AIV 端点仍对齐，热态墙钟没有低于单 AIV。",
            },
            {
                "date": "2026-12-17",
                "change": "FHE-NTT-10：进程墙钟拆开。NTT+INTT 热态 launch 约 350 µs，约 7 s 在 aclInit 与 aclFinalize。",
            },
        ],
        "nodes": nodes(),
    }
    check(doc)
    OUT.parent.mkdir(parents=True, exist_ok=True)
    header = (
        "# 由 ascend950-tests/test_fhe/scripts/gen_repro_rg.py 生成。\n"
        "# 重跑：python3 ascend950-tests/test_fhe/scripts/gen_repro_rg.py\n"
        "# 校验：python3 thirdparty/reasoning-graph-skill/scripts/rg_validate.py "
        f"--yaml {OUT.relative_to(ROOT)}\n"
    )
    OUT.write_text(header + yaml.safe_dump(doc, allow_unicode=True, sort_keys=False), encoding="utf-8")
    print(f"OK: {OUT} nodes={len(doc['nodes'])}")


if __name__ == "__main__":
    main()
