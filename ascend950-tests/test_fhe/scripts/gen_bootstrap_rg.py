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
            "在 Ascend 950 上实现与 NiFHE/OpenFHE 风格一致的 CKKS-RNS 自举时，"
            "第一刀到完整 EvalBootstrap 的积木顺序是什么？",
            status="answered",
            answered_by="D-IMPL-ORDER",
        ),
        Q(
            "Q-EXPORT-QP",
            "contract",
            "Q/P 素数与各阶段塔数导出了吗？",
            "历史参数只给出 55/60 bit 与 depth 37。写核前必须从 NiFHE 运行上下文"
            "导出完整 Q/P 列表、顺序和各阶段保留塔数。此项未导出则不能宣称参数对齐。",
            status="open",
        ),
        Q(
            "Q-EXPORT-EVALMOD",
            "stage",
            "Chebyshev 系数与倍角次数导出了吗？",
            "EvalMod 的多项式次数、倍角次数、pre/post/correction 与旋转索引"
            "必须从运行上下文导出。未导出前不得猜次数或替换逼近函数。",
            status="open",
        ),
        Q(
            "Q-950-LATENCY",
            "metric",
            "950 热态自举时延是多少？",
            "正确基线建立之后才测量设备完成同步内的热态时延。"
            "论文 910B4 的约 0.95 s 不是这个数。",
            status="open",
            deps=["D-IMPL-ORDER"],
        ),
        F(
            "F-CKKS-RNS",
            "contract",
            "方案是 CKKS-RNS 自举",
            "采用 OpenFHE CKKS-RNS 与 NiFHE 的执行路径。不是 BFV/BGV 自举，也不是 PQC 算法。",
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
            "55/60 bit 或 NiFHE 的 56-bit 双 limb 用精确整数模与 RNS。"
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
            "F-BIT-EXACT",
            "metric",
            "每一阶段对 CPU reference 逐比特",
            "流水怎么重叠可以变，算出来的比特不能变。"
            "门禁是 npu/kernels/check.py 相对 CPU reference。CAModel 核对结果，时延用真机。",
            evidence=npu,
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
            "论文三件设计排在正确基线之后",
            "Boundary-Optimized NTT、Compact Shoup、Cost-Aware Parallel Tiling "
            "是 NPUFHE 的后续优化名，不是第一刀的替换方案。引用时写明 910B4 还是 950。",
            evidence=paper,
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
            "上一阶段逐比特通过才进入下一阶段",
            "由逐比特门禁和固定阶段顺序得到：每一步先与同参数 CPU reference 核对，再接线。",
            ["F-BIT-EXACT", "J-STAGE-ORDER", "F-PIPE"],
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
            "优化开关晚于正确基线",
            "BSGS、NTT 域累加和论文三件设计都在逐比特基线之后做 A/B。"
            "对照时密钥、输入和核数不变。时延数字不与 910B4 论文混加。",
            ["F-PAPER-LATER", "F-METRIC-SPLIT", "J-GATE", "F-BOOT-NTT"],
            derivation="defeasible",
        ),
        D(
            "D-IMPL-ORDER",
            "deliver",
            "五步实现，资料只认本子项目图",
            "1 精确模加模乘、NTT/INTT 与 RNS；2 基转换、rescale、重线性化、旋转与密钥切换；"
            "3 双向线性变换；4 Chebyshev 与倍角；5 串成完整自举并做输出对齐。"
            "写码与排错先读 test_fhe/docs/kb 与本图。",
            ["J-SUBSTRATE", "J-STAGE-ORDER", "J-FULL-SLOT-BRANCH", "J-GATE"],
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
        "updated": "2026-12-15",
        "review": {
            "last_reviewed": "2026-12-15",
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
            }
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
