#!/usr/bin/env python3
"""Generate per-operator × platform optimization-technique Reasoning Graphs.

Focus: implementation techniques + reasoning chains (Q→F→J→D).
Avoid packing raw ΣTD tables as capability nodes.

Usage:
  python3 scripts/rg_generators/gen_opt_tech_rgs.py
"""
from __future__ import annotations

from pathlib import Path
from typing import Any

import yaml

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / "docs/specs/reasoning-graphs"

CONFIG = {
    "required_fields": ["domain"],
    "id_prefix_by_kind": {
        "fact": "F",
        "inference": "J",
        "decision": "D",
        "question": "Q",
    },
    "domain_pattern": (
        "^(goals|route|sync|ub-fuse|microkernel|hash|host-orch|"
        "batch-vf|topology|reject|metric|platform|deliver)$"
    ),
    "fact_provenance_values": ["observation", "measurement", "doc", "env-api"],
    "inference_derivation_values": ["deductive", "defeasible"],
    "decision_by_values": ["human", "agent"],
}


def F(id_: str, domain: str, title: str, statement: str, *,
      provenance: str = "doc", basis: str = "stated",
      evidence: str | None = None, deps: list[str] | None = None,
      status: str = "verified") -> dict[str, Any]:
    n: dict[str, Any] = {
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
        n["evidence"] = evidence
    return n


def J(id_: str, domain: str, title: str, statement: str, deps: list[str], *,
      derivation: str = "deductive", basis: str = "stated",
      status: str = "verified", targets: list[str] | None = None,
      evidence: str | None = None) -> dict[str, Any]:
    n: dict[str, Any] = {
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
        n["targets"] = targets
    if evidence:
        n["evidence"] = evidence
    return n


def D(id_: str, domain: str, title: str, statement: str, deps: list[str], *,
      by: str = "human", status: str = "active",
      targets: list[str] | None = None) -> dict[str, Any]:
    n: dict[str, Any] = {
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
        n["targets"] = targets
    return n


def Q(id_: str, domain: str, title: str, statement: str, *,
      status: str = "open", answered_by: str | None = None,
      deps: list[str] | None = None) -> dict[str, Any]:
    n: dict[str, Any] = {
        "id": id_,
        "domain": domain,
        "kind": "question",
        "title": title,
        "statement": statement,
        "deps": deps or [],
        "status": status,
    }
    if answered_by:
        n["answered_by"] = answered_by
    return n


# ─── shared brick packs ───────────────────────────────────────────────

def kem_shared_910() -> list[dict[str, Any]]:
    return [
        Q("Q-OPT-STACK", "goals",
          "本算子靠哪些可迁移优化技术站得住？",
          "相对「堆实测数字」，哪些实现技术形成可复用推理链，足以指导写码与选型？（平台特化见同图其它 Q）",
          status="answered", answered_by="J-OPT-STACK-CLOSED"),

        F("F-DUAL-ROUTE", "route",
          "Ops12 双路线：cube-ntt MIX 与 aiv-ntt",
          "stable ML-KEM 每参数组交付 cube-ntt（MIX AIC+AIV）与 aiv-ntt（纯 AIV）两条正交实现；I/O 可对齐，核体不可互抄。",
          evidence="docs/notes/F203-ML-KEM-优化方法.tex；examples/stable/ml-kem/"),
        F("F-TAG5T-CUBE", "route",
          "Cube 线 NTT = Tag5T / 2s1e poly-batch",
          "cube-ntt 变换段采用 Tag5T/2s1e：Encode、int8 MMAD、RouteA 与 mod；S1–S3 禁 Gather；完整 poly 驻留单 AIV。",
          evidence="docs/notes/MLKEM-NTT-实现总结.md"),
        F("F-AIV-BUTTERFLY", "route",
          "AIV 线 NTT = 向量蝶形 / Gather 路径",
          "aiv-ntt 在 Vector 核上完成蝶形；无 Cube MMAD、无 CrossCore 变换握手。",
          evidence="docs/notes/ML-KEM-优化技术与性能瓶颈概况.md §2.5"),

        F("F-SHORT-CROSSCORE", "sync",
          "短 CrossCore：可达 Wait↔Set；禁 SoftSync / flag 5·7",
          "MIX 只允许已验证短 flag（常用 1/3/4）；自造 SoftSync 与 flag 5/7 在本仓复现挂死；AIC 在 Wait 中禁 SyncAll。",
          provenance="observation", basis="experiment",
          evidence="docs/rg-ascendc-engineering.yaml；docs/notes/MIX-Encrypt-Encaps-反卡死拓扑技术总结.md"),
        F("F-PIPE-NARROW", "sync",
          "PipeBarrier 收窄到真实依赖窗",
          "过宽 PipeBarrier 制造虚假低 tick 与多余串行；KeyGen prep 等路径已把屏障收窄到真实生产者-消费者窗。",
          evidence="docs/notes/F203-KeyGen-prep-Pipe细同步技术总结.md"),

        F("F-UB-RESIDE", "ub-fuse",
          "NTT↔内积 UB 驻留：中间态不落 GM",
          "行级内积与相邻 NTT/INTT 同驻 UB；lazy mod；避免每段 GM 往返。",
          evidence="docs/notes/F203-2s1e-NTT内积UB融合技术总结.md"),
        F("F-1LAUNCH-DEVICE", "ub-fuse",
          "生产路径目标：设备全链 + 少 Host launch",
          "Ops12 生产契约趋向 1-launch：ρ/t̂/r 等在设备内生成或解码；Host 预喂中间态会造成假绿。",
          provenance="observation", basis="experiment",
          evidence="docs/rg-ascendc-engineering.yaml D-DEVICE-FULL-IO-CONTRACT"),

        F("F-SAMPLENTT-VEC", "microkernel",
          "SampleNTT：672B XOF + 向量 rejection",
          "单 poly SampleNTT 以 SHAKE 出流为主瓶颈；rej 走向量路径；正确性优先于极限 unroll。",
          evidence="docs/notes/F203-Alg7-SampleNTT-单poly技术总结.md"),
        F("F-CBD-ETA2", "microkernel",
          "CBD η=2：双 AIV + MTE2 热路径",
          "η=2 CBD 经 SWAR/LUT 演进到双 AIV 协作 + MTE2 搬移，是 prep 段可迁移微内核。",
          evidence="docs/notes/F203-CBD-eta2-性能优化技术总结.md"),
        F("F-BYTEENC-PF", "microkernel",
          "ByteEncode₁₂ 向量 + prefetch",
          "12-bit 编码走向量散射/prefetch；编码段与全链路均可复用同一开关族。",
          evidence="docs/notes/F203-ByteEncode12-prefetch技术总结.md"),
        F("F-COMPRESS-INT", "microkernel",
          "Compress/Decompress 统一整数舍入",
          "压缩用统一整数舍入常数（如 2^37/q 系），向量路径与 liboqs 定点对齐。",
          evidence="docs/notes/F203-Compress-Decompress-统一整数舍入技术总结.md"),

        F("F-SHAKE-INLINE", "hash",
          "双 AIV SHAKE ProcessInline（local blockIdx）",
          "内嵌 SHAKE 必须用本 AIV 的 local blockIdx；误用外层 idx 会导致 Â 分片错误。",
          provenance="observation", basis="experiment",
          evidence="docs/notes/F203-KeyGen-prep双AIV与SHAKE内嵌技术总结.md"),
        F("F-KECCAK-FAST", "hash",
          "Keccak PermuteFast / R4 标量挤出",
          "共享库 Keccak 走 PermuteFast 与 R4 标量快路径；改善哈希内核，不自动等于 e2e 主导段变快。",
          evidence="docs/notes/ML-KEM-优化技术与性能瓶颈概况.md §2.4"),

        F("F-MULTI-INST-910", "topology",
          "910B 满核：每核一完整算子实例",
          "契约：每 AI Core / AIV 上跑 1 份完整算子；AIV 上限 40、Cube 上限 20；禁止单核批量×N。",
          evidence="docs/notes/ML-KEM-满卡多实例吞吐模型.md"),
        F("F-ETA-DEF", "metric",
          "并行效率 η 定义为 ΣTD(N=1)/ΣTD(N)",
          "满核读数用 η 衡量并行效率；与主口径 ΣTD 配套，不是独立优化旋钮。",
          evidence="docs/notes/ML-KEM-满卡多实例吞吐模型.md"),
        F("F-REJECT-MATMUL-NTT", "route",
          "废弃：NTT 内宽表 Matmul+Gather",
          "Matmul<> 宽表/Gather NTT 路线已废弃；不得再作优化起点。",
          provenance="doc", basis="stated",
          evidence="docs/notes/NTT-Matmul路线废弃说明.md"),
        F("F-REJECT-LIMBSPLIT", "route",
          "禁止 limbsplit / 零垫凑 k",
          "参数组必须真几何；禁止 pad-to-4/8 或 limb 面对半冒充并行。",
          evidence="docs/specs/fips203-mlkem768-parameter-card.md"),

        F("F-METRIC-SIGMATD", "metric",
          "算子性能主口径 = ΣTD（非 Host wall）",
          "1-launch 路径主栏为 msprof Task Duration 求和；T_io 仅旁注；禁 wall 冒充算力。",
          evidence="qa/pqc_operators_perf_910B3.md"),

        J("J-ROUTE-PICK", "route",
          "同正确性下按算子成本画像选型路线",
          "cube-ntt 与 aiv-ntt 成本画像不同：前者常利好 KeyGen/Encrypt/Encaps/Decaps，后者常使 Decrypt 更短。选型跟画像。",
          ["F-DUAL-ROUTE", "F-TAG5T-CUBE", "F-AIV-BUTTERFLY"],
          targets=["Q-OPT-STACK"],
          evidence="docs/notes/ML-KEM-优化技术与性能瓶颈概况.md §2.5"),
        J("J-FUSE-NEEDS-SYNC", "ub-fuse",
          "UB 融合收益以短 CrossCore / 窄 Pipe 为前提",
          "中间态不落 GM 只有在 MIX 握手可达且屏障不过宽时才可兑现；否则融合扩大挂死面。",
          ["F-UB-RESIDE", "F-SHORT-CROSSCORE", "F-PIPE-NARROW"],
          evidence="docs/notes/MIX-Encrypt-Encaps-反卡死拓扑技术总结.md"),
        J("J-HASH-NOT-AUTO-E2E", "hash",
          "哈希微优化 ≠ 自动 e2e 跃迁",
          "PermuteFast/R4 改善共享哈希路径；若哈希非主导段，e2e 主口径可近似持平。优化叙事必须落到主导段技术。",
          ["F-KECCAK-FAST", "F-METRIC-SIGMATD"],
          derivation="defeasible", basis="experiment",
          evidence="docs/notes/ML-KEM-优化技术与性能瓶颈概况.md §2.4"),
        J("J-OPT-STACK-CLOSED", "deliver",
          "910 优化栈 = 双路线 + UB融合 + 微内核 + 短同步 + 满核实例模型",
          "可迁移能力由路线/融合/微内核/同步/拓扑组成；拒绝路径与假口径从栈中显式剔除。",
          ["J-ROUTE-PICK", "J-FUSE-NEEDS-SYNC", "F-SAMPLENTT-VEC", "F-CBD-ETA2",
           "F-BYTEENC-PF", "F-COMPRESS-INT", "F-SHAKE-INLINE", "J-HASH-NOT-AUTO-E2E",
           "F-1LAUNCH-DEVICE", "F-MULTI-INST-910", "F-ETA-DEF", "F-REJECT-MATMUL-NTT", "F-REJECT-LIMBSPLIT"],
          targets=["Q-OPT-STACK"]),

        D("D-KEEP-DUAL-ROUTE", "route",
          "交付保留双路线；业务按算子选型",
          "Ops12 双路线并存；推荐 Decrypt 偏 aiv、Encaps/KeyGen 偏 cube，但不删另一线。",
          ["J-ROUTE-PICK"], targets=["Q-OPT-STACK"]),
        D("D-BAN-REJECTED-PATHS", "route",
          "生产禁 Matmul-NTT / limbsplit / SoftSync",
          "废弃与禁止项不得重回生产热路径；新优化只能叠在已验证栈上。",
          ["F-REJECT-MATMUL-NTT", "F-REJECT-LIMBSPLIT", "F-SHORT-CROSSCORE"]),
    ]


def kem_shared_950() -> list[dict[str, Any]]:
    return [
        Q("Q-950-OPT-FORK", "goals",
          "950 上优化栈应走稳定移植还是 RegTensor 重写？",
          "在 Ascend950PR 上，同一算子的性能跃迁来自「核数/适配」还是「RegTensor VF 新编程模型」？二者如何分叉进图谱？",
          status="answered", answered_by="J-950-TWO-PATHS"),

        F("F-950-TOPO", "topology",
          "950PR 拓扑：28 AIC / 56 AIV",
          "真机满核契约：Cube MULTI_INST≤28、AIV≤56；禁止沿用 910 的 20/40 规划满核。",
          evidence="ascend950-tests/STRUCTURE.md；ascend950-tests/PERF-950PR-probe-stable-ops-lean.md"),
        F("F-950-STABLE-NO-REG", "platform",
          "stable 移植树零 RegTensor",
          "probe-stable-ops-950 / examples/stable 热路径仍为 LocalTensor+DataCopy+Tag5T；无 RegTensor/__simd_vf__。",
          provenance="observation", basis="experiment",
          evidence="docs/notes/T-stable-on-950-适配与RegTensor评估.md"),
        F("F-950-PORT-PARITY", "platform",
          "无 RegTensor 时 MI=1 与 910 大体同级",
          "同口径 ΣTD：KEM/PKE 中位≈0.99×910，DSA≈1.07×，SLH≈1.04×——说明当前 stable 代码上 950 未因 SoC 自动变快。",
          provenance="measurement", basis="experiment",
          evidence="ascend950-tests/PERF-950PR-probe-stable-ops-lean.md"),
        F("F-950-GM-GATE", "sync",
          "跨 launch GM 可见性需 GATE_950 / CopyWordsToGm 纪律",
          "950 上 DSA 等跨 Host-launch 路径须显式保证 GM 可见；属适配层，不是 RegTensor。",
          provenance="observation", basis="experiment",
          evidence="ascend950-tests/probe-stable-ops-950/STATUS.md"),
        F("F-950-BATCH-HOST", "host-orch",
          "批处理路径：Host + independent_batch",
          "ascend950-tests 批处理树以 Host 编排 + independent_batch 一次 API 吃 B 请求；口径为 Host ops/s，与 ΣTD 分表。",
          evidence="ascend950-tests/INDEX.md；docs/notes/F203-ML-KEM-优化方法.tex §950"),
        F("F-950-REGTENSOR", "batch-vf",
          "RegTensor + __simd_vf__ 仅在批处理热路径",
          "950 批处理核用 RegTensor / __simd_callee__（__NPU_ARCH__==3510）；寄存器蝶形 NTT，不替换 Tag5T Cube 生产栈。",
          evidence="docs/notes/T-stable-on-950-适配与RegTensor评估.md；ascend950-tests batch *_vf.hpp"),
        F("F-950-TILE", "batch-vf",
          "请求分核 tiling：bid / InputStride / OutputStride",
          "批处理把 B 请求切到多核：每核处理 tile；布局与 910 MULTI_INST「每核一完整算子」不同。",
          evidence="docs/notes/F203-ML-KEM-优化方法.tex §950"),
        F("F-950-METRIC-SPLIT", "metric",
          "950 双口径隔离：stable=ΣTD；batch=ops/s",
          "禁止把批处理 ops/s 填入 910 by-route 或 stable lean 表；禁止用 Host wall 冒充 ΣTD。",
          evidence="ascend950-tests/PERF-950PR-probe-stable-ops-lean.md"),

        J("J-950-PORT-NO-SPEEDUP", "platform",
          "只做适配、不做 RegTensor 时，单核吞吐不应指望跃迁",
          "无 RegTensor 的 stable 移植加上 MI=1 同级读数，说明「性能没有变化」是预期结论。",
          ["F-950-STABLE-NO-REG", "F-950-PORT-PARITY", "F-950-GM-GATE"],
          derivation="defeasible", basis="experiment",
          evidence="ascend950-tests/PERF-950PR-probe-stable-ops-lean.md"),
        J("J-950-VF-IS-REWRITE", "batch-vf",
          "RegTensor 提速 = 换编程模型，不是机械替换 LocalTensor",
          "VF/寄存器 SIMD 与 UB 融合+Tag5T 是不同热路径；不能对 stable 做类型名替换式快改。",
          ["F-950-REGTENSOR", "F-950-STABLE-NO-REG", "F-950-BATCH-HOST"],
          evidence="docs/notes/T-stable-on-950-适配与RegTensor评估.md"),
        J("J-950-TWO-PATHS", "deliver",
          "950 图谱必须分叉：stable-port vs batch-vf",
          "满核吞吐可吃 56/28 拓扑；单核跃迁只可能来自 batch-vf。两路径技术点禁止焊成一个节点。",
          ["J-950-PORT-NO-SPEEDUP", "J-950-VF-IS-REWRITE", "F-950-TOPO", "F-950-METRIC-SPLIT", "F-950-TILE"],
          targets=["Q-950-OPT-FORK"]),

        D("D-950-KEEP-FORK", "deliver",
          "文档与实现隔离：R0 移植 / R1+ VF 分列",
          "R0=stable 上 950 跑通；RegTensor 单独立项。性能表与 RG 均按叉路记账。",
          ["J-950-TWO-PATHS"], targets=["Q-950-OPT-FORK"]),
        D("D-950-FULLCHIP-N", "topology",
          "满核规划只用 56 AIV / 28 Cube",
          "mc950/fullchip 脚本与文档禁止默认 40/20/35（除非显式 ALLOW_910_N）。",
          ["F-950-TOPO"]),
    ]


def dsa_shared_910() -> list[dict[str, Any]]:
    return [
        Q("Q-DSA-OPT", "goals",
          "ML-DSA 可迁移的优化技术栈是什么？",
          "相对参数组战役日记，哪些实现技术（1-launch、cube bat16、拒采墙、分片 T_pipe）构成推理链？（平台特化见同图其它 Q）",
          status="answered", answered_by="J-DSA-STACK"),

        F("F-DSA-ROUTES", "route",
          "DSA 三路径：aiv-ntt / cube-ntt / aiv-ntt-shard",
          "stable 保留三树：单用例主看 aiv-ntt；aiv-ntt-shard 为多 Host-launch 辅助；cube-ntt 作对照。shard 主口径 T_pipe。",
          evidence="qa/2026-11/2026-11-12-MLDSA-单用例主看AIV-Cube对照.md"),
        F("F-DSA-DEVICE-EXPANDA", "route",
          "Cube Sign/Verify 生产路径 = 设备 ExpandA",
          "禁 Host `A_expand.bin` 预扩捷径；ExpandA 必须在 NPU 端到端计入墙。",
          evidence="docs/notes/F204-ML-DSA-cube-ExpandA-910B3重测计划.md"),
        F("F-DSA-CUBE-SV-AFTER-EXPANDA", "metric",
          "设备 ExpandA 后 Cube SV 相对 AIV 无整体优势",
          "910B3：Cube Sign/Verify 6/6 慢于同参数 AIV；950PR：仅 44 Sign 略快，其余 SV/KeyGen 无整体优势。旧「Cube 多数更快」来自 Host-Â 假象。",
          provenance="measurement", basis="experiment",
          evidence="qa/pqc_operators_perf_910B3.md §5"),
        F("F-DSA-1LAUNCH", "ub-fuse",
          "aiv/cube 生产目标 1-launch 设备全链",
          "KeyGen/Sign/Verify 在 aiv 与 cube 线上以单 launch 跑完设备路径；中间态不靠 Host 预喂（含禁 Host-Â）。",
          evidence="docs/notes/F204-ML-DSA-cube-ntt-KEM式驻留与实验战役.md"),
        F("F-DSA-KEM-SHELL", "sync",
          "Cube DSA 复用 KEM 式 MIX 驻留壳",
          "CrossCore/SyncAll 壳层从 KEM cube 战役迁移，避免为 DSA 另造握手方言。",
          evidence="docs/notes/F204-ML-DSA-cube-ntt-KEM式驻留与实验战役.md"),
        F("F-DSA-CUBE-BAT16", "route",
          "Cube 线 NTT/INTT 走 bat16 壳",
          "cube-ntt 复用 KEM 式 MIX 壳与 bat16 变换批；禁把 aiv 核体贴进 cube。",
          evidence="docs/rg-mldsa-cube-keygen.yaml"),
        F("F-DSA-SHORT-CC", "sync",
          "Cube 线继承短 CrossCore / SyncAll 纪律",
          "与 KEM MIX 相同：可达 Wait/Set、禁 SoftSync、禁 AIC-Wait 中 SyncAll。",
          evidence="docs/rg-ascendc-engineering.yaml"),
        F("F-DSA-PARAM-NOT-STACK", "route",
          "44/65/87 是参数变体，不是三套优化栈",
          "γ/τ 等差异进证据与门禁；优化技术（launch/bat16/同步）跨参数组复用。",
          evidence="docs/notes/F204-ML-DSA-cube-ntt-KEM式驻留与实验战役.md"),
        F("F-DSA-SHARD-TPIPE", "host-orch",
          "aiv-ntt-shard：多 launch + T_pipe 主栏",
          "分片路径用 Host 多 launch 编排；性能主口径为 T_pipe（掐头去尾流水），不是单核 ΣTD。",
          evidence="qa/pqc_operators_perf_by_route.md §7"),
        F("F-DSA-SHARD-N16", "topology",
          "shard 设计宽 N=16（非满核宣传）",
          "aiv-ntt-shard 交付栏按设计分片宽度验收，不与 AIV 满核 40 混称。",
          evidence="qa/2026-11/2026-11-02-MLDSA-stable多核单用例目录决策.md"),
        F("F-DSA-FAIR-KAPPA", "reject",
          "Sign 拒采环：公平 κ 对照与满墙 SyncAll",
          "生产保持每轮满墙同步；条件跳过 cs2/ct0 墙在 CPU twin 挂死，已 REJECT。",
          provenance="observation", basis="experiment",
          evidence="qa/2026-10/2026-10-04-cube-Sign-拒采跳墙负结果.md"),
        F("F-DSA-SK-SPLIT-65", "ub-fuse",
          "65 sk 大对象须分墙驻留（s1/s2/t0）",
          "参数组 65 的 secret 布局迫使分墙，禁止无脑拼批 16+1。",
          evidence="docs/rg-mldsa-cube-sign.yaml"),
        F("F-DSA-METRIC", "metric",
          "1-launch 用 ΣTD；shard 用 T_pipe",
          "路线决定主口径；禁止用 shard 的 T_pipe 填 1-launch ΣTD 栏。",
          evidence="qa/pqc_operators_perf_910B3.md"),
        F("F-DSA-HASH-SHARED", "hash",
          "DSA 哈希走共享 Keccak/SHAKE 微内核",
          "与 KEM 共享 PermuteFast 等挤出；Sign/Verify 仍可能哈希占比高。",
          evidence="library/shared/keccak_f1600_kernel"),

        J("J-DSA-CUBE-STACK", "sync",
          "Cube DSA 可迁移壳 = KEM MIX 壳 ⊕ bat16 ⊕ 短 CrossCore",
          "先继承壳与同步纪律，再谈算子特有拒采/编码。",
          ["F-DSA-KEM-SHELL", "F-DSA-CUBE-BAT16", "F-DSA-SHORT-CC"]),
        J("J-DSA-ROUTE-METRIC", "metric",
          "路线选型同时选定主口径",
          "选 aiv/cube 则主口径为 ΣTD；选 shard 则主口径为 T_pipe。优化比较必须先对齐口径。",
          ["F-DSA-ROUTES", "F-DSA-SHARD-TPIPE", "F-DSA-METRIC", "F-DSA-SHARD-N16"]),
        J("J-DSA-AIV-FIRST", "route",
          "单用例主看 AIV：ExpandA 后 Cube 不作默认快路径",
          "完整设备 ExpandA 路径上 Cube SV 无整体性能优势 → 单用例实现与读表优先 aiv-ntt（MI=1），shard 辅助，cube 对照。",
          ["F-DSA-ROUTES", "F-DSA-DEVICE-EXPANDA", "F-DSA-CUBE-SV-AFTER-EXPANDA", "J-DSA-ROUTE-METRIC"]),
        J("J-DSA-STACK", "deliver",
          "DSA 优化栈 = AIV 1-launch 主路径 +（可选）shard + Cube 对照壳",
          "拒采跳墙不进生产；Cube 仍保留 bat16/短同步壳作对照；参数组差异是证据变体，不是另起技术栈。",
          ["F-DSA-1LAUNCH", "J-DSA-CUBE-STACK", "F-DSA-FAIR-KAPPA", "F-DSA-PARAM-NOT-STACK",
           "F-DSA-SK-SPLIT-65", "F-DSA-HASH-SHARED", "J-DSA-ROUTE-METRIC", "J-DSA-AIV-FIRST"],
          targets=["Q-DSA-OPT"]),

        D("D-DSA-KEEP-1LAUNCH", "ub-fuse",
          "aiv/cube 默认 1-launch；shard 单独记账",
          "不把 shard 编排倒灌进 1-launch 核；跳墙优化保持 REJECT。",
          ["J-DSA-STACK", "F-DSA-FAIR-KAPPA"], targets=["Q-DSA-OPT"]),
        D("D-DSA-AIV-FIRST", "route",
          "单用例主看 AIV；shard 辅助；Cube 对照组",
          "910B3 与 950PR 同结论。不删 cube-ntt；不把 Host-Â 捷径当生产路径；新优化默认先开 aiv-ntt MI=1。",
          ["J-DSA-AIV-FIRST", "J-DSA-STACK"], targets=["Q-DSA-OPT"]),
        D("D-DSA-NO-PARAM-FORK-STACK", "route",
          "禁止按 44/65/87 复制三套优化叙事",
          "新参数组只补参数影响与 tests_ok；不重写 bat16/同步/launch 技术栈。",
          ["F-DSA-PARAM-NOT-STACK", "J-DSA-STACK"]),
    ]


def dsa_shared_950() -> list[dict[str, Any]]:
    return [
        Q("Q-DSA-950", "goals",
          "DSA 在 950 上哪些技术是新的、哪些只是移植？",
          status="answered", answered_by="J-DSA-950-FORK",
          statement="stable 移植 vs 批处理 VF 如何分叉？满核 N 与跨 launch GM 适配落在哪一侧？"),
        F("F-DSA-950-PORT", "platform",
          "stable DSA 上 950：同 1-launch/cube/aiv 技术，无 RegTensor",
          "probe-stable-ops-950 的 DSA 树复用 910 优化栈；MI=1 相对 910 约 1.07×（略慢），属移植画像；单用例选型同 910（AIV 主 / Cube 对照）。",
          provenance="measurement", basis="experiment",
          evidence="ascend950-tests/PERF-950PR-probe-stable-ops-lean.md"),
        F("F-DSA-950-N", "topology",
          "满核 aiv@56 / cube@28；shard 仍 N=16 设计宽",
          "mc950 吃满 56/28；Cube Sign/Verify 满核按 N=28（真 AIC）；aiv-ntt-shard 保持设计分片宽 16，不在 mc950 内冒充满核。",
          evidence="ascend950-tests/PERF-950PR-probe-stable-ops-lean.md"),
        F("F-DSA-950-EXPANDA-SV", "metric",
          "950 Cube SV 设备 ExpandA 后相对 AIV 大体更慢",
          "stamp 20261111T111507Z：相对旧 Host-Â 升 16%–92%；相对同表 AIV 仅 44 Sign 略快。",
          provenance="measurement", basis="experiment",
          evidence="docs/notes/F204-ML-DSA-cube-ExpandA-950PR重测计划.md"),
        F("F-DSA-950-GM", "sync",
          "跨 launch GM：CopyWordsToGm / GATE_950",
          "950 适配层补齐跨 launch 可见性；这是正确性门禁技术，不是吞吐跃迁技术。",
          evidence="ascend950-tests/probe-stable-ops-950/STATUS.md"),
        F("F-DSA-950-BATCH-VF", "batch-vf",
          "批处理 DSA：matrix/sparse 等 VF 积木",
          "F204 batch-950 树可走 RegTensor VF；与 stable Sign/Verify 核体分列。",
          evidence="ascend950-tests/INDEX.md"),
        J("J-DSA-950-FORK", "deliver",
          "DSA-950 = 移植栈 + 拓扑/GM 适配；VF 另账；单用例跟 AIV",
          "无 RegTensor 时不预期单核明显变快；满核看 56/28；ExpandA 后 Cube 作对照；VF 只出现在 batch 叉路。",
          ["F-DSA-950-PORT", "F-DSA-950-N", "F-DSA-950-GM", "F-DSA-950-BATCH-VF",
           "F-DSA-950-EXPANDA-SV", "D-DSA-AIV-FIRST"],
          targets=["Q-DSA-950"]),
        D("D-DSA-950-ISOLATE", "deliver",
          "stable lean 与 batch ops/s 分表；禁止混填",
          "RG 与 PERF 均按叉路；shard@16 不得标成满核；读表先 AIV。",
          ["J-DSA-950-FORK", "D-DSA-AIV-FIRST"], targets=["Q-DSA-950"]),
    ]


def slh_shared_910() -> list[dict[str, Any]]:
    return [
        Q("Q-SLH-OPT", "goals",
          "SLH-DSA 的优化技术主线是什么？",
          "哈希路径、挂批、SHARD+预构造图如何连成推理链（而非只贴 T_pipe 表）？（平台特化见同图其它 Q）",
          status="answered", answered_by="J-SLH-STACK"),
        F("F-SLH-HASH-PATH", "hash",
          "默认热路径：OneShot + PermuteFast（+ SHA2 state_seeded）",
          "F205 最优哈希路径以 OneShot/PermuteFast 为默认；SHA2 可 state_seeded；向量批哈希为可选调度。",
          evidence="docs/notes/F205-SLH-DSA-最优哈希路径实验计划.md"),
        F("F-SLH-SHAKE-VS-SHA2", "hash",
          "SHAKE 与 SHA2 后端技术分列",
          "哈希后端不同则微内核与 state 管理不同；同算子下 shake/sha2 是变体节点，不是混核。",
          evidence="docs/notes/F205-SHA2算法调研与AscendC实现路径.md"),
        F("F-SLH-VEC-SCHED", "hash",
          "向量批哈希调度是可选旁路",
          "批哈希/向量调度可挂到 OneShot 主线之外；默认生产仍以最优标量/OneShot 路径为准。",
          evidence="docs/rg-slhdsa-shake-vec.yaml"),
        F("F-SLH-SAME-STEP", "batch-vf",
          "FORS/WOTS same-step 挂批（可选）",
          "同一步多缓冲挂批可提升哈希处理带宽；Sign 上常默认关闭，以免扰动尾部画像。",
          evidence="docs/notes/F205-SLH-DSA-E5-Sign挂批设计.md"),
        F("F-SLH-LANE", "batch-vf",
          "多缓冲 lane 模型服务挂批",
          "挂批依赖明确的 lane/缓冲模型；无模型时强行挂批只增加编排复杂度。",
          evidence="docs/notes/F205-SLH-DSA-E5-Sign挂批设计.md"),
        F("F-SLH-SHARD-GRAPH", "host-orch",
          "现行多核默认：SHARD + 预构造图，主栏 T_pipe",
          "MULTI_INST 分片 + SLH_GRAPH_ORCH 重放；T_pipe 掐头去尾；单核 1-launch ΣTD 仅作基线旁注。",
          evidence="qa/pqc_operators_perf_910B3.md 表9"),
        F("F-SLH-GRAPH-REUSE", "host-orch",
          "预构造图：一次建图、多次 ExecuteAsync 重放",
          "图 setup 成本不进 T_pipe；优化重点是可重放段结构（KeyGen 2 段；Sign/Verify ≈1+2d）。",
          evidence="qa/2026-10/2026-10-29-SLH-T_pipe口径与重测.md"),
        F("F-SLH-METRIC", "metric",
          "单核 ΣTD ≠ 图路径 T_pipe",
          "表9 明确两列不同口径；禁止用单核 ΣTD 与图 T_pipe 严谨对拍冒充加速比。",
          evidence="qa/pqc_operators_perf_910B3.md §9"),
        F("F-SLH-HOST-COLD", "host-orch",
          "Host 冷启动与图重放必须分列记账",
          "冷启动/建图成本不可摊进稳态 T_pipe；优化叙事要标明测的是哪一段。",
          evidence="docs/rg-slhdsa-shake128-host.yaml"),

        J("J-SLH-HASH-FIRST", "hash",
          "SLH 单核优化优先打哈希微内核",
          "相对多项式 NTT 算子，SLH 主导段更常在哈希；OneShot/PermuteFast/state_seeded 是第一刀。",
          ["F-SLH-HASH-PATH", "F-SLH-SHAKE-VS-SHA2", "F-SLH-VEC-SCHED"]),
        J("J-SLH-MULTI", "host-orch",
          "多核优化优先打 SHARD+预构造图，而非堆单核 ΣTD",
          "T_pipe 主栏 + 图重用决定满核叙事；挂批只是可选放大器。",
          ["F-SLH-SHARD-GRAPH", "F-SLH-GRAPH-REUSE", "F-SLH-SAME-STEP", "F-SLH-LANE", "F-SLH-METRIC", "F-SLH-HOST-COLD"]),
        J("J-SLH-STACK", "deliver",
          "SLH 优化 = 哈希微内核 +（可选）挂批 + SHARD/图编排",
          "端到端快慢首先看哈希路径与 Host 图编排，其次才是单核 Task Duration。",
          ["J-SLH-HASH-FIRST", "J-SLH-MULTI"],
          targets=["Q-SLH-OPT"]),
        D("D-SLH-GRAPH-DEFAULT", "host-orch",
          "多核交付默认 SHARD+图；单核 ΣTD 不作满核主栏",
          "优化叙事与验收按 T_pipe；挂批开关按算子画像单独决策。",
          ["J-SLH-STACK"], targets=["Q-SLH-OPT"]),
        D("D-SLH-HASH-DEFAULT", "hash",
          "生产默认 OneShot/PermuteFast；向量批哈希非默认",
          "SHAKE/SHA2 分后端维护；不把 vec 调度偷偷写成唯一真理。",
          ["J-SLH-HASH-FIRST"]),
    ]


def slh_shared_950() -> list[dict[str, Any]]:
    return [
        Q("Q-SLH-950", "goals",
          "SLH 上 950：移植哈希/图路径还是重写 VF？",
          status="answered", answered_by="J-SLH-950",
          statement="stable lean 显示无 RegTensor 时单核约 1.04×910；满核吃 56 AIV 的 SHARD+图。"),
        F("F-SLH-950-PORT", "platform",
          "stable SLH 移植：同 OneShot/图编排，无 RegTensor",
          "950 lean 复用 F205 技术；SHAKE 单核略慢、SHA2 近持平——符合「未换编程模型」预期。",
          provenance="measurement", basis="experiment",
          evidence="ascend950-tests/PERF-950PR-probe-stable-ops-lean.md"),
        F("F-SLH-950-N56", "topology",
          "SLH SHARD+图满核 N≤56",
          "mc950 覆盖 SLH shard@56；禁止按 910 的 35 规划 950 满核。",
          evidence="ascend950-tests/PERF-950PR-probe-stable-ops-lean.md §8"),
        J("J-SLH-950", "deliver",
          "SLH-950 主线仍是哈希+图；拓扑放大并行度",
          "无 VF 重写时，能力增长来自 56 路分片而非单核算法跃迁。",
          ["F-SLH-950-PORT", "F-SLH-950-N56"],
          targets=["Q-SLH-950"]),
        D("D-SLH-950-KEEP", "deliver",
          "保持 SHARD+图默认；RegTensor 不进本线",
          "本算子 950 RG 不把批处理 VF 焊进 stable SLH 结论。",
          ["J-SLH-950"], targets=["Q-SLH-950"]),
    ]


# ─── per-operator overlays ────────────────────────────────────────────

def overlay_pke_keygen_910() -> list[dict[str, Any]]:
    return [
        Q("Q-OP", "goals", "PKE KeyGen 的关键优化链是什么？",
          "prep 双 AIV、NTT 域驻留、编码微内核如何推出 KeyGen 写码决策？",
          status="answered", answered_by="J-OP-CLOSED"),
        F("F-KG-PREP-SPLIT", "ub-fuse",
          "KeyGen = prep(Â+CBD) + compute(NTT/编码)",
          "prep/compute 切分使双 AIV 采样与后续变换可独立优化；KEM 变体再叠 H(ek)/dk 尾。",
          evidence="docs/notes/F203-KeyGen-prep双AIV与SHAKE内嵌技术总结.md"),
        F("F-KG-STAY-NTT", "ub-fuse",
          "KeyGen 保持 NTT 域：不对 Â 做 INTT",
          "公钥多项式以 NTT 域交出；避免无意义 INTT↔NTT 往返。",
          evidence="docs/rg-ascendc-engineering.yaml F-KEYGEN-STAYS-NTT-DOMAIN"),
        F("F-KG-A-DUAL", "microkernel",
          "Â 采样双 AIV 8+8 分片",
          "Matrix Â 行/块在双 AIV 间划分；依赖 ProcessInline 的正确 blockIdx。",
          evidence="docs/notes/F203-KeyGen-prep双AIV与SHAKE内嵌技术总结.md"),
        J("J-KG-PREP-TECH", "microkernel",
          "prep 加速链：双 AIV Â + CBD η2 + 窄 Pipe + Inline SHAKE",
          "KeyGen 前半段瓶颈在采样/哈希，应用微内核组合而非先融 Cube。",
          ["F-KG-PREP-SPLIT", "F-KG-A-DUAL", "F-CBD-ETA2", "F-SHAKE-INLINE", "F-PIPE-NARROW"]),
        J("J-KG-COMPUTE-TECH", "ub-fuse",
          "compute 链：Tag5T/aiv NTT + ByteEncode + NTT 域驻留",
          "变换与编码叠在 UB/路线栈上；保持 NTT 域减少往返。",
          ["F-KG-STAY-NTT", "F-TAG5T-CUBE", "F-AIV-BUTTERFLY", "F-BYTEENC-PF", "J-FUSE-NEEDS-SYNC"]),
        J("J-OP-CLOSED", "deliver",
          "PKE KeyGen = prep 微内核链 ⊕ compute 变换/编码链 ⊕ 双路线选型",
          "优化实施顺序：先修 Inline/分片正确性，再收窄 Pipe，再叠编码向量化，最后按画像选 cube/aiv。",
          ["J-KG-PREP-TECH", "J-KG-COMPUTE-TECH", "J-ROUTE-PICK", "J-OPT-STACK-CLOSED"],
          targets=["Q-OP", "Q-OPT-STACK"]),
        D("D-OP", "deliver",
          "KeyGen 生产：prep 双 AIV + 驻留 NTT 域 + 双路线保留",
          "禁止为追 tick 引入 Host 预生成 Â；禁止 INTT 后再 NTT 的往返。",
          ["J-OP-CLOSED"], targets=["Q-OP"]),
    ]


def overlay_pke_encrypt_910() -> list[dict[str, Any]]:
    return [
        Q("Q-OP", "goals", "Encrypt 关键优化链是什么？",
          "行 18–19 UB 驻留、SampleNTT、Compress 如何约束 Encrypt 实现？",
          status="answered", answered_by="J-OP-CLOSED"),
        F("F-ENC-ROW1819", "ub-fuse",
          "Encrypt compute 行 18–19：内积与 INTT 的 UB 驻留",
          "关键算术段保持 UB 驻留，避免内积与 INTT 之间落 GM。",
          evidence="docs/notes/F203-Encrypt-compute-行18-19-UB驻留技术总结.md"),
        F("F-ENC-IO", "deliver",
          "Encrypt I/O 契约：输入 ek|m|r，输出 c（设备内）",
          "生产输入仅为契约字节+表；coins/中间态不作 Host case 输入。",
          evidence="docs/rg-encrypt-cann-ntt.yaml"),
        J("J-ENC-HOT", "ub-fuse",
          "Encrypt 热路径 = SampleNTT/CBD ⊕ UB 驻留内积/INTT ⊕ Compress",
          "aiv 线上 Encrypt 往往更贵，优化应落在变换与驻留，而不是只挤哈希 R4。",
          ["F-ENC-ROW1819", "F-SAMPLENTT-VEC", "F-CBD-ETA2", "F-COMPRESS-INT", "J-FUSE-NEEDS-SYNC", "J-HASH-NOT-AUTO-E2E"]),
        J("J-OP-CLOSED", "deliver",
          "Encrypt 实施：短 CrossCore 上的 UB 驻留 + 微内核 + 双路线",
          "cann-ntt 与 aiv-vector 正交；共享 I/O 契约，不共享核体。",
          ["J-ENC-HOT", "F-ENC-IO", "F-SHORT-CROSSCORE", "J-ROUTE-PICK", "J-OPT-STACK-CLOSED"],
          targets=["Q-OP"]),
        D("D-OP", "deliver",
          "Encrypt：默认追求 UB 驻留 1-launch；禁 SoftSync 深融合赌运气",
          "融合不得破坏可达握手；aiv/cube 分目录维护。",
          ["J-OP-CLOSED"], targets=["Q-OP"]),
    ]


def overlay_pke_decrypt_910() -> list[dict[str, Any]]:
    return [
        Q("Q-OP", "goals", "Decrypt 关键优化链是什么？",
          "为何生产收成 1-kernel，又为何常偏 aiv-ntt？",
          status="answered", answered_by="J-OP-CLOSED"),
        F("F-DEC-1KERNEL", "ub-fuse",
          "生产 Decrypt = 1-kernel 融合（历史 2-launch 已退役）",
          "早期 NTT‖INTT 双 launch 仅作反卡死重建；生产收束为单核融合路径。",
          evidence="docs/notes/F203-Alg15-Decrypt-2launch编排技术总结.md"),
        F("F-DEC-AIV-BIAS", "route",
          "Decrypt 成本画像常利好 aiv-ntt",
          "同参数下 aiv Decrypt ΣTD 往往短于 cube；选型跟画像。",
          provenance="measurement", basis="experiment",
          evidence="qa/pqc_operators_perf_910B3.md §3"),
        J("J-DEC-FUSE", "ub-fuse",
          "Decrypt 融合前提：Decompress + NTT/内积 + 短同步纪律",
          "1-kernel 收益来自少 launch与少 GM；MIX 上若拆分，仅允许已验证 NTT/INTT 拆墙模式。",
          ["F-DEC-1KERNEL", "F-COMPRESS-INT", "F-UB-RESIDE", "F-SHORT-CROSSCORE"]),
        J("J-OP-CLOSED", "deliver",
          "Decrypt = 1-kernel 融合 ⊕ 偏 aiv 选型 ⊕ 共享微内核",
          "不要把 Encaps 的 cube 偏好硬套到 Decrypt。",
          ["J-DEC-FUSE", "F-DEC-AIV-BIAS", "J-ROUTE-PICK", "J-OPT-STACK-CLOSED"],
          targets=["Q-OP"]),
        D("D-OP", "deliver",
          "Decrypt 生产保持 1-kernel；推荐业务侧偏 aiv",
          "双路线仍保留作回归；禁止无门禁回退 2-launch 当「优化」。",
          ["J-OP-CLOSED"], targets=["Q-OP"]),
    ]


def overlay_kem_keygen_910() -> list[dict[str, Any]]:
    return [
        Q("Q-OP", "goals", "KEM KeyGen 相对 PKE KeyGen 多哪些优化点？",
          status="answered", answered_by="J-OP-CLOSED",
          statement="H(ek)/dk 尾如何内嵌而不破坏 prep/compute 切分？"),
        F("F-KEMKG-TAIL", "hash",
          "KEM KeyGen 尾：H(ek) 与 dk 拼装在设备内",
          "相对 PKE KeyGen，多哈希与秘密拼装；应嵌在同一 launch，避免 Host 拼 dk。",
          evidence="docs/notes/F203-KEM-Alg19-KeyGen设备全链技术总结.md"),
        J("J-KEMKG", "deliver",
          "KEM KeyGen = PKE KeyGen 链 ⊕ 设备内 FO/哈希尾",
          "prep/compute 技术全继承；额外优化点在尾部哈希与写回编排，不在重新发明 NTT。",
          ["F-KEMKG-TAIL", "F-KECCAK-FAST", "F-KG-PREP-SPLIT", "F-KG-STAY-NTT", "J-KG-PREP-TECH", "J-KG-COMPUTE-TECH"],
          targets=["Q-OP"]),
        J("J-OP-CLOSED", "deliver",
          "实施顺序：先稳 PKE KeyGen 链，再内嵌 KEM 尾",
          "禁止 Host 冒充 H(ek)；双路线与满核实例模型不变。",
          ["J-KEMKG", "J-OPT-STACK-CLOSED", "F-1LAUNCH-DEVICE"],
          targets=["Q-OP"]),
        D("D-OP", "deliver",
          "KEM KeyGen：设备全链 1-launch；复用 PKE prep 微内核",
          "尾部哈希走共享 Keccak；不新开 Host 段。",
          ["J-OP-CLOSED"], targets=["Q-OP"]),
    ]


def overlay_kem_encaps_910() -> list[dict[str, Any]]:
    return [
        Q("Q-OP", "goals", "Encaps 优化如何挂靠 Encrypt？",
          status="answered", answered_by="J-OP-CLOSED",
          statement="FO 尾与 Encrypt 变换段如何分工？aiv 上为何经 Encrypt 优化？"),
        F("F-ENCAP-EQ", "deliver",
          "Encaps = FO + Encrypt（同 launch）",
          "相对 Encrypt 只多哈希/FO；变换热路径应与 Encrypt 共享技术，而不是复制第二套 NTT。",
          evidence="docs/notes/F203-KEM-Alg20-Encaps设备全链技术总结.md"),
        F("F-ENCAP-VIA-ENC", "route",
          "aiv 上 Encaps 优化入口 = Encrypt 变换段",
          "工程决策：aiv Encaps 成本主要由 Encrypt 同类变换主导，优先优化 Encrypt 再复用。",
          evidence="docs/rg-ascendc-engineering.yaml D-OPT-AIV-ENCAPS-VIA-ENCRYPT"),
        J("J-ENCAP", "ub-fuse",
          "Encaps 优化链 = Encrypt UB/微内核链 ⊕ FO 哈希尾",
          "cube 线吃 Tag5T+驻留；aiv 线先打 Encrypt；FO 尾用共享哈希，不指望 R4 单独翻盘 e2e。",
          ["F-ENCAP-EQ", "F-ENCAP-VIA-ENC", "F-ENC-ROW1819", "F-SAMPLENTT-VEC", "F-COMPRESS-INT", "J-HASH-NOT-AUTO-E2E"]),
        J("J-OP-CLOSED", "deliver",
          "Encaps 与 Encrypt 共核体技术；FO 尾设备内闭合",
          "I/O 契约为 ek|m 入、c|K 出；禁 Host 预置中间态。",
          ["J-ENCAP", "F-1LAUNCH-DEVICE", "J-ROUTE-PICK", "J-OPT-STACK-CLOSED"],
          targets=["Q-OP"]),
        D("D-OP", "deliver",
          "Encaps：复用 Encrypt 驻留链；FO 尾内嵌；双路线保留",
          "aiv 优化工单挂 Encrypt；cube 优化挂 Tag5T/UB。",
          ["J-OP-CLOSED"], targets=["Q-OP"]),
    ]


def overlay_kem_decaps_910() -> list[dict[str, Any]]:
    return [
        Q("Q-OP", "goals", "Decaps 作为最重 e2e，优化技术如何叠加？",
          status="answered", answered_by="J-OP-CLOSED",
          statement="Decrypt + re-Encrypt + FO select 如何在少 launch 下组合？"),
        F("F-DECAP-COMPOSE", "ub-fuse",
          "Decaps = Decrypt + re-Encrypt + FO 选择",
          "端到端最重；技术上复用 Decrypt/Encrypt 链，外加常数时间选择与哈希。",
          evidence="docs/notes/F203-KEM-Alg21-Decaps设备全链与SIM单session技术总结.md"),
        J("J-DECAP", "ub-fuse",
          "Decaps 优化 = 融合 Decrypt/Encrypt 技术 ⊕ 短同步 ⊕ 少 launch",
          "瓶颈常在两侧变换与握手等待；应减少 GM/launch，而不是只堆满核 N。",
          ["F-DECAP-COMPOSE", "F-DEC-1KERNEL", "F-ENC-ROW1819", "J-FUSE-NEEDS-SYNC", "F-SHORT-CROSSCORE"]),
        J("J-OP-CLOSED", "deliver",
          "Decaps 实施：组合已验证子链，严禁另造 SoftSync 捷径",
          "满核仍遵循每核一实例；主口径 ΣTD。",
          ["J-DECAP", "F-MULTI-INST-910", "J-OPT-STACK-CLOSED", "D-BAN-REJECTED-PATHS"],
          targets=["Q-OP"]),
        D("D-OP", "deliver",
          "Decaps 保持设备全链少 launch；复用 Decrypt/Encrypt 决策",
          "不把两侧路线偏好冲突地硬焊；按子段画像选择实现。",
          ["J-OP-CLOSED"], targets=["Q-OP"]),
    ]


def overlay_kem_op_950(op_key: str) -> list[dict[str, Any]]:
    """950 overlay: inherit technique narrative + fork."""
    titles = {
        "pke-keygen": "PKE KeyGen",
        "pke-encrypt": "PKE Encrypt",
        "pke-decrypt": "PKE Decrypt",
        "kem-keygen": "KEM KeyGen",
        "kem-encaps": "KEM Encaps",
        "kem-decaps": "KEM Decaps",
    }
    name = titles[op_key]
    nodes = [
        Q("Q-OP-950", "goals", f"{name} 在 950 上优化从哪条叉路来？",
          f"稳定移植能否改变 {name} 单核画像？RegTensor 批处理是否另算？",
          status="answered", answered_by="J-OP-950"),
        F("F-OP-950-INHERIT", "platform",
          f"stable {name} 继承 910 同款优化技术栈",
          "LocalTensor/Tag5T/UB/短 CrossCore/微内核均保留；950 侧新增的是 SOC/GM/核数适配。",
          evidence="docs/notes/T-stable-on-950-适配与RegTensor评估.md"),
        F("F-OP-950-SAME-STACK", "platform",
          f"{name} 的 stable-port 热路径与 910 技术点同构",
          "未引入 RegTensor/VF 时，本算子可引用的优化技术集合与 910 图一致。",
          evidence="docs/notes/T-stable-on-950-适配与RegTensor评估.md"),
        J("J-OP-950-PORT", "platform",
          f"{name} 走 stable-port 时适用「单核无代差」结论",
          "F-OP-950-SAME-STACK 落在 J-950-PORT-NO-SPEEDUP 的前提内；「性能没有变化」是技术结论。",
          ["F-OP-950-INHERIT", "F-OP-950-SAME-STACK", "J-950-PORT-NO-SPEEDUP"],
          evidence="ascend950-tests/PERF-950PR-probe-stable-ops-lean.md"),
        J("J-OP-950-VF", "batch-vf",
          f"若要 {name} 单核/批量跃迁，必须走 batch-vf 叉路",
          "independent_batch + RegTensor tiling/VF 与 stable 核分列；指标改 ops/s。",
          ["J-950-VF-IS-REWRITE", "F-950-BATCH-HOST", "F-950-TILE"]),
        J("J-OP-950", "deliver",
          f"{name}@950：移植链回答「能跑且同级」；VF 链回答「如何变快」",
          "满核吞吐可读 56/28；勿把满核增益误读成单核算法优化成功。",
          ["J-OP-950-PORT", "J-OP-950-VF", "J-950-TWO-PATHS", "F-950-TOPO"],
          targets=["Q-OP-950", "Q-950-OPT-FORK"]),
        D("D-OP-950", "deliver",
          f"{name}：R0 维持 910 技术栈；RegTensor 单独立项",
          "RG/PERF/目录三者一致分叉；禁止把 batch ops/s 写入本算子 stable 结论。",
          ["J-OP-950", "D-950-KEEP-FORK"], targets=["Q-OP-950"]),
    ]
    # decrypt special: aiv bias may still hold
    if op_key == "pke-decrypt":
        nodes.insert(-2, J("J-DEC-950-AIV", "route",
          "Decrypt 在 950 上仍可见 aiv/cube 画像差（甚至 cube 相对更快的个例）",
          "路线选型技术仍有效；个例快慢属画像，不是 RegTensor 收益。",
          ["F-OP-950-INHERIT", "J-ROUTE-PICK"],
          basis="experiment"))
        # fix deps of J-OP-950 to include this — rebuild last J
        nodes = [n for n in nodes if n["id"] != "J-OP-950"]
        nodes.append(J("J-OP-950", "deliver",
          f"{name}@950：移植链回答「能跑且同级」；VF 链回答「如何变快」",
          "满核吞吐可读 56/28；路线画像继续指导选型。",
          ["J-OP-950-PORT", "J-OP-950-VF", "J-DEC-950-AIV", "J-950-TWO-PATHS", "F-950-TOPO"],
          targets=["Q-OP-950", "Q-950-OPT-FORK"]))
    return nodes


def overlay_dsa_keygen_910() -> list[dict[str, Any]]:
    return [
        Q("Q-OP", "goals", "DSA KeyGen 关键实现技术？",
          status="answered", answered_by="J-OP-CLOSED",
          statement="PACK 路径、cube bat16、1-launch 如何连接？"),
        F("F-DSAKG-PACK", "microkernel",
          "KeyGen 含 GM pack / 编码写出路径",
          "pk/sk 打包是可独立优化的微内核，需遵守 Local+DataCopy 写回纪律。",
          evidence="docs/notes/F204-ML-DSA-KeyGen-PACK与HostKEYGEN-aiv-ntt.md"),
        J("J-DSAKG", "deliver",
          "KeyGen = 1-launch 采样/变换 ⊕ pack 微内核 ⊕（cube）bat16/短同步",
          "参数组 44/65/87 是证据变体；技术栈不按参数组分叉。",
          ["F-DSAKG-PACK", "F-DSA-1LAUNCH", "F-DSA-CUBE-BAT16", "F-DSA-SHORT-CC"]),
        J("J-OP-CLOSED", "deliver",
          "DSA KeyGen 优化实施不换编程模型，只叠驻留与 pack",
          "shard 路径另计 T_pipe，不倒灌。",
          ["J-DSAKG", "J-DSA-STACK"], targets=["Q-OP"]),
        D("D-OP", "deliver",
          "KeyGen 默认 aiv/cube 1-launch；pack 走已验证写出",
          "禁 SoftSync；禁把 87 硬套进 44/65 源码冒充。",
          ["J-OP-CLOSED"], targets=["Q-OP"]),
    ]


def overlay_dsa_sign_910() -> list[dict[str, Any]]:
    return [
        Q("Q-OP", "goals", "DSA Sign 关键优化与拒绝项？",
          status="answered", answered_by="J-OP-CLOSED",
          statement="拒采墙、UB 热路径、公平 κ 如何约束 Sign？"),
        F("F-SIGN-UB", "ub-fuse",
          "Sign 热路径追求 UB 驻留（hint/多项式中间态）",
          "减少 GM 往返；与 1-launch 设备全链一致。",
          evidence="docs/notes/F204-ML-DSA-cube-Sign-波与44探针设计.md"),
        J("J-SIGN", "reject",
          "Sign 可优化驻留与 bat16；不可条件跳墙",
          "F-DSA-FAIR-KAPPA 否定跳墙；优化空间在变换/哈希/驻留，不在破坏同步的「聪明跳过」。",
          ["F-SIGN-UB", "F-DSA-FAIR-KAPPA", "F-DSA-CUBE-BAT16", "F-DSA-1LAUNCH"]),
        J("J-OP-CLOSED", "deliver",
          "Sign 技术闭环：1-launch ⊕ 满墙拒采 ⊕ 路线口径分离",
          "shard Sign 用 T_pipe；勿与 1-launch ΣTD 混比。",
          ["J-SIGN", "J-DSA-ROUTE-METRIC", "J-DSA-STACK"], targets=["Q-OP"]),
        D("D-OP", "deliver",
          "Sign 生产：满墙 SyncAll；跳墙保持 REJECT",
          "cube/aiv 分目录；公平 κ 对照只作测量设计。",
          ["J-OP-CLOSED"], targets=["Q-OP"]),
    ]


def overlay_dsa_verify_910() -> list[dict[str, Any]]:
    return [
        Q("Q-OP", "goals", "DSA Verify 关键技术？",
          status="answered", answered_by="J-OP-CLOSED",
          statement="accept/reject 路径、稀疏/算术向量化如何进栈？"),
        F("F-VER-ARITH", "microkernel",
          "Verify 可用 arith-vec / 稀疏路径加速多项式算术",
          "在保持 1-launch 契约下，算术向量化是可迁移微内核。",
          evidence="docs/notes/F204-ML-DSA-arith-vec-kb.md"),
        J("J-VER", "deliver",
          "Verify = 1-launch 编码/哈希/算术 ⊕（cube）bat16 ⊕ 可选 arith-vec",
          "无拒采环；优化焦点在算术与哈希微内核。",
          ["F-VER-ARITH", "F-DSA-1LAUNCH", "F-DSA-CUBE-BAT16", "F-KECCAK-FAST" if False else "F-DSA-SHORT-CC"]),
        J("J-OP-CLOSED", "deliver",
          "Verify 实施：微内核可叠，路线与口径不可混",
          "shard Verify 主栏 T_pipe。",
          ["J-VER", "J-DSA-ROUTE-METRIC", "J-DSA-STACK"], targets=["Q-OP"]),
        D("D-OP", "deliver",
          "Verify 保持 1-launch；arith-vec 按探针门禁合入",
          "不与 Sign 拒采技术混用。",
          ["J-OP-CLOSED"], targets=["Q-OP"]),
    ]


def overlay_dsa_op_950(op: str) -> list[dict[str, Any]]:
    return [
        Q("Q-OP-950", "goals", f"DSA {op} @950 的技术分叉？",
          status="answered", answered_by="J-OP-950",
          statement="移植栈 vs VF；满核与 GM 适配落点。"),
        F("F-OP-950-INHERIT", "platform",
          f"stable DSA {op} 继承 910 技术，无 RegTensor",
          "优化技术点与 910 图同构；950 增量在拓扑与 GM。",
          evidence="docs/notes/T-stable-on-950-适配与RegTensor评估.md"),
        J("J-OP-950", "deliver",
          f"{op}@950：同级单核 + 56/28 并行；VF 另账",
          "J-DSA-950-FORK 适用于本算子。",
          ["F-OP-950-INHERIT", "J-DSA-950-FORK"],
          targets=["Q-OP-950"]),
        D("D-OP-950", "deliver",
          f"DSA {op}：维持 910 决策；950 只追加拓扑/GM/隔离决策",
          "不把 batch VF 写进 stable Sign/Verify/KeyGen 结论。",
          ["J-OP-950", "D-DSA-950-ISOLATE"],
          targets=["Q-OP-950"]),
    ]


def overlay_slh_op_910(op: str) -> list[dict[str, Any]]:
    extra_f = []
    extra_j = []
    if op == "sign":
        extra_f.append(F("F-SIGN-BATCH-OPT", "batch-vf",
          "Sign 挂批默认谨慎开启",
          "same-step 挂批可能改尾部画像；默认策略偏关，按画像打开。",
          evidence="docs/notes/F205-SLH-DSA-E5-Sign挂批设计.md"))
        extra_j.append(J("J-SIGN-BATCH", "batch-vf",
          "Sign 优先稳哈希路径与图编排，挂批是可选项",
          "不要把挂批当 Sign 主优化必选项。",
          ["F-SIGN-BATCH-OPT", "F-SLH-HASH-PATH", "F-SLH-SHARD-GRAPH"]))
    if op == "keygen":
        extra_j.append(J("J-KG-HASH", "hash",
          "KeyGen 对 OneShot/PermuteFast 更敏感",
          "相对 Sign，KeyGen 更常成为「哈希路径优于 CPU」的窗口；优化优先打哈希微内核。",
          ["F-SLH-HASH-PATH", "F-SLH-SHARD-GRAPH"]))
    if op == "verify":
        extra_j.append(J("J-VER-GRAPH", "host-orch",
          "Verify 多核收益主要来自 SHARD+图，而非单核 ΣTD 微调",
          "短 Verify 更易被 Host 编排左右；主栏看 T_pipe。",
          ["F-SLH-SHARD-GRAPH", "F-SLH-METRIC"]))

    deps_closed = ["J-SLH-STACK"] + [n["id"] for n in extra_j]
    return [
        Q("Q-OP", "goals", f"SLH {op} 的优化推理链？",
          status="answered", answered_by="J-OP-CLOSED",
          statement="哈希 / 挂批 / 图编排如何约束本算子？"),
        *extra_f,
        *extra_j,
        J("J-OP-CLOSED", "deliver",
          f"SLH {op} = 共享哈希/图栈 ⊕ 算子特定开关",
          "技术结论优先于单次 T_pipe 数字。",
          deps_closed, targets=["Q-OP"]),
        D("D-OP", "deliver",
          f"SLH {op}：默认 OneShot 路径 + 多核 SHARD+图",
          "挂批与向量调度按算子决策，不全局强开。",
          ["J-OP-CLOSED", "D-SLH-GRAPH-DEFAULT"], targets=["Q-OP"]),
    ]


def overlay_slh_op_950(op: str) -> list[dict[str, Any]]:
    return [
        Q("Q-OP-950", "goals", f"SLH {op} @950？",
          status="answered", answered_by="J-OP-950",
          statement="移植 vs 拓扑放大。"),
        J("J-OP-950", "deliver",
          f"{op}@950 继承 F205 技术；并行度吃 56",
          "无 RegTensor 则单核近似持平；满核看 shard@56。",
          ["J-SLH-950"], targets=["Q-OP-950"]),
        D("D-OP-950", "deliver",
          f"SLH {op}：保持图默认；不引入 RegTensor 叙事",
          "与 stable lean 表一致。",
          ["J-OP-950", "D-SLH-950-KEEP"],
          targets=["Q-OP-950"]),
    ]


# ─── assemble graphs ─────────────────────────────────────────────────

def dump(path: Path, title: str, nodes: list[dict[str, Any]], note: str) -> None:
    # dedupe by id (shared packs may overlap when composing carefully)
    seen: dict[str, dict[str, Any]] = {}
    for n in nodes:
        if n["id"] in seen:
            continue
        seen[n["id"]] = n
    ordered = list(seen.values())

    # validate deps exist
    ids = {n["id"] for n in ordered}
    for n in ordered:
        for d in n.get("deps") or []:
            if d not in ids:
                raise SystemExit(f"{path.name}: missing dep {d} from {n['id']}")
        ab = n.get("answered_by")
        if ab and ab not in ids:
            raise SystemExit(f"{path.name}: answered_by {ab} missing for {n['id']}")

    doc = {
        "version": 1,
        "title": title,
        "updated": "2026-11-07",
        "review": {
            "last_reviewed": "2026-11-07",
            "note": note,
        },
        "config": CONFIG,
        "nodes": ordered,
        "changelog": [
            {
                "date": "2026-11-07",
                "change": (
                    "按算子×平台重绘：重心=优化实现技术推理链；"
                    "少放纯实验结果节点；950 显式分叉 stable-port / batch-vf。"
                ),
            }
        ],
    }

    path.parent.mkdir(parents=True, exist_ok=True)
    # Prefer block style for readability
    class LiteralDumper(yaml.SafeDumper):
        pass

    def str_presenter(dumper, data):
        if len(data) > 88 or "\n" in data:
            return dumper.represent_scalar("tag:yaml.org,2002:str", data, style=">")
        return dumper.represent_scalar("tag:yaml.org,2002:str", data)

    LiteralDumper.add_representer(str, str_presenter)

    text = yaml.dump(
        doc,
        Dumper=LiteralDumper,
        allow_unicode=True,
        sort_keys=False,
        width=100,
        default_flow_style=False,
    )
    # yaml.dump may use > folded; fine for validate
    path.write_text(text, encoding="utf-8")
    print(f"wrote {path.relative_to(ROOT)} ({len(ordered)} nodes)")


def fix_dsa_verify_deps():
    """placeholder — actual fix inline in overlay"""
    pass


# Fix Verify overlay: remove bogus F-KECCAK ternary
def overlay_dsa_verify_910_fixed() -> list[dict[str, Any]]:
    return [
        Q("Q-OP", "goals", "DSA Verify 关键技术？",
          status="answered", answered_by="J-OP-CLOSED",
          statement="accept/reject 路径、稀疏/算术向量化如何进栈？"),
        F("F-VER-ARITH", "microkernel",
          "Verify 可用 arith-vec / 稀疏路径加速多项式算术",
          "在保持 1-launch 契约下，算术向量化是可迁移微内核。",
          evidence="docs/notes/F204-ML-DSA-arith-vec-kb.md"),
        J("J-VER", "deliver",
          "Verify = 1-launch 编码/哈希/算术 ⊕（cube）bat16 ⊕ 可选 arith-vec",
          "无拒采环；优化焦点在算术与哈希微内核。",
          ["F-VER-ARITH", "F-DSA-1LAUNCH", "F-DSA-CUBE-BAT16", "F-DSA-SHORT-CC"]),
        J("J-OP-CLOSED", "deliver",
          "Verify 实施：微内核可叠，路线与口径不可混",
          "shard Verify 主栏 T_pipe。",
          ["J-VER", "J-DSA-ROUTE-METRIC", "J-DSA-STACK"], targets=["Q-OP"]),
        D("D-OP", "deliver",
          "Verify 保持 1-launch；arith-vec 按探针门禁合入",
          "不与 Sign 拒采技术混用。",
          ["J-OP-CLOSED"], targets=["Q-OP"]),
    ]


def main() -> None:
    note910 = (
        "优化实现技术推理图（Ascend910B3）。"
        "共享工程反卡死细节见 docs/rg-ascendc-engineering.yaml；本图不重复堆战役刀号。"
    )
    note950 = (
        "优化实现技术推理图（Ascend950PR）。"
        "强制分叉：stable-port（无 RegTensor，单核≈910）vs batch-vf（RegTensor/independent_batch）。"
    )

    kem_ops = [
        ("mlkem-pke-keygen", "PKE KeyGen", overlay_pke_keygen_910),
        ("mlkem-pke-encrypt", "PKE Encrypt", overlay_pke_encrypt_910),
        ("mlkem-pke-decrypt", "PKE Decrypt", overlay_pke_decrypt_910),
        ("mlkem-kem-keygen", "KEM KeyGen", overlay_kem_keygen_910),
        ("mlkem-kem-encaps", "KEM Encaps", overlay_kem_encaps_910),
        ("mlkem-kem-decaps", "KEM Decaps", overlay_kem_decaps_910),
    ]

    def bricks_keygen_chain() -> list[dict[str, Any]]:
        return [
            F("F-KG-PREP-SPLIT", "ub-fuse",
              "KeyGen = prep(Â+CBD) + compute(NTT/编码)",
              "prep/compute 切分使双 AIV 采样与后续变换可独立优化。",
              evidence="docs/notes/F203-KeyGen-prep双AIV与SHAKE内嵌技术总结.md"),
            F("F-KG-STAY-NTT", "ub-fuse",
              "KeyGen 保持 NTT 域：不对 Â 做 INTT",
              "公钥多项式以 NTT 域交出；避免无意义 INTT↔NTT 往返。",
              evidence="docs/rg-ascendc-engineering.yaml"),
            F("F-KG-A-DUAL", "microkernel",
              "Â 采样双 AIV 8+8 分片",
              "Matrix Â 行/块在双 AIV 间划分；依赖 ProcessInline 的正确 blockIdx。",
              evidence="docs/notes/F203-KeyGen-prep双AIV与SHAKE内嵌技术总结.md"),
            J("J-KG-PREP-TECH", "microkernel",
              "prep 加速链：双 AIV Â + CBD η2 + 窄 Pipe + Inline SHAKE",
              "KeyGen 前半段瓶颈在采样/哈希，应用微内核组合而非先融 Cube。",
              ["F-KG-PREP-SPLIT", "F-KG-A-DUAL", "F-CBD-ETA2", "F-SHAKE-INLINE", "F-PIPE-NARROW"]),
            J("J-KG-COMPUTE-TECH", "ub-fuse",
              "compute 链：Tag5T/aiv NTT + ByteEncode + NTT 域驻留",
              "变换与编码叠在 UB/路线栈上；保持 NTT 域减少往返。",
              ["F-KG-STAY-NTT", "F-TAG5T-CUBE", "F-AIV-BUTTERFLY", "F-BYTEENC-PF", "J-FUSE-NEEDS-SYNC"]),
        ]

    def bricks_encrypt_chain() -> list[dict[str, Any]]:
        return [
            F("F-ENC-ROW1819", "ub-fuse",
              "Encrypt compute 行 18–19：内积与 INTT 的 UB 驻留",
              "关键算术段保持 UB 驻留，避免内积与 INTT 之间落 GM。",
              evidence="docs/notes/F203-Encrypt-compute-行18-19-UB驻留技术总结.md"),
        ]

    def bricks_decrypt_chain() -> list[dict[str, Any]]:
        return [
            F("F-DEC-1KERNEL", "ub-fuse",
              "生产 Decrypt = 1-kernel 融合（历史 2-launch 已退役）",
              "早期 NTT 与 INTT 双 launch 仅作反卡死重建；生产收束为单核融合路径。",
              evidence="docs/notes/F203-Alg15-Decrypt-2launch编排技术总结.md"),
        ]

    kem_bricks = {
        "pke-keygen": bricks_keygen_chain,
        "pke-encrypt": bricks_encrypt_chain,
        "pke-decrypt": bricks_decrypt_chain,
        "kem-keygen": bricks_keygen_chain,
        "kem-encaps": bricks_encrypt_chain,
        "kem-decaps": lambda: bricks_decrypt_chain() + bricks_encrypt_chain(),
    }

    for key, title, overlay_fn in kem_ops:
        op_short = key.replace("mlkem-", "")
        bricks = kem_bricks[op_short]()
        nodes = kem_shared_910() + bricks + overlay_fn()
        dump(OUT / f"rg-{key}-910.yaml",
             f"ML-KEM · {title} · Ascend910 · 优化技术推理图",
             nodes, note910)
        nodes950 = kem_shared_910() + bricks + overlay_fn() + kem_shared_950() + overlay_kem_op_950(op_short)
        dump(OUT / f"rg-{key}-950.yaml",
             f"ML-KEM · {title} · Ascend950 · 优化技术推理图",
             nodes950, note950)

    dsa = [
        ("mldsa-keygen", "KeyGen", overlay_dsa_keygen_910),
        ("mldsa-sign", "Sign", overlay_dsa_sign_910),
        ("mldsa-verify", "Verify", overlay_dsa_verify_910_fixed),
    ]
    for key, title, overlay_fn in dsa:
        # DSA may reference F-KECCAK? verify fixed doesn't. Sign/Keygen don't need kem shared.
        nodes = dsa_shared_910() + overlay_fn()
        dump(OUT / f"rg-{key}-910.yaml",
             f"ML-DSA · {title} · Ascend910 · 优化技术推理图",
             nodes, note910)
        op = key.replace("mldsa-", "")
        nodes950 = dsa_shared_910() + overlay_fn() + dsa_shared_950() + overlay_dsa_op_950(op)
        dump(OUT / f"rg-{key}-950.yaml",
             f"ML-DSA · {title} · Ascend950 · 优化技术推理图",
             nodes950, note950)

    for op in ("keygen", "sign", "verify"):
        nodes = slh_shared_910() + overlay_slh_op_910(op)
        dump(OUT / f"rg-slhdsa-{op}-910.yaml",
             f"SLH-DSA · {op} · Ascend910 · 优化技术推理图",
             nodes, note910)
        nodes950 = slh_shared_910() + overlay_slh_op_910(op) + slh_shared_950() + overlay_slh_op_950(op)
        dump(OUT / f"rg-slhdsa-{op}-950.yaml",
             f"SLH-DSA · {op} · Ascend950 · 优化技术推理图",
             nodes950, note950)

    # INDEX
    index = """# reasoning-graphs — 算子×平台优化技术推理图谱

> **2026-11-07**：按「每个算子一张图、910/950 分开」重绘。重心是**优化实现技术**与 **Q→F→J→D 推理链**；少放纯实验结果点。\
> **2026-11-12**：ML-DSA 单用例 **AIV 主 / Cube 对照**（设备 ExpandA 后）写入 DSA 共享节点。\
> 共享工程反卡死机制仍见 [`docs/rg-ascendc-engineering.yaml`](../../rg-ascendc-engineering.yaml)。\
> 校验：`python3 thirdparty/reasoning-graph-skill/scripts/rg_validate.py --yaml <file>` · 可视化：`python3 scripts/rg_viz.py --yaml <file> --out <file.viz.html>`。

## 设计原则

1. **一算子一图**：ML-KEM Ops12 六算子、ML-DSA 三算子、SLH-DSA 三算子。
2. **平台分叉**：`*-910.yaml` / `*-950.yaml`；950 内再分 `stable-port`（无 RegTensor⇒单核≈910）与 `batch-vf`（RegTensor）。
3. **技术进图、数字少进图**：ΣTD/ops 表留在 `qa/` 与 PERF；图上只保留支撑技术结论所必需的薄测量事实。
4. **生成器**：[`scripts/rg_generators/gen_opt_tech_rgs.py`](../../../scripts/rg_generators/gen_opt_tech_rgs.py)（可重跑；手改请回写生成器）。

## 目录

| 算子 | 910 | 950 |
|------|-----|-----|
| ML-KEM PKE KeyGen | [rg-mlkem-pke-keygen-910](rg-mlkem-pke-keygen-910.yaml) | [rg-mlkem-pke-keygen-950](rg-mlkem-pke-keygen-950.yaml) |
| ML-KEM PKE Encrypt | [rg-mlkem-pke-encrypt-910](rg-mlkem-pke-encrypt-910.yaml) | [rg-mlkem-pke-encrypt-950](rg-mlkem-pke-encrypt-950.yaml) |
| ML-KEM PKE Decrypt | [rg-mlkem-pke-decrypt-910](rg-mlkem-pke-decrypt-910.yaml) | [rg-mlkem-pke-decrypt-950](rg-mlkem-pke-decrypt-950.yaml) |
| ML-KEM KEM KeyGen | [rg-mlkem-kem-keygen-910](rg-mlkem-kem-keygen-910.yaml) | [rg-mlkem-kem-keygen-950](rg-mlkem-kem-keygen-950.yaml) |
| ML-KEM KEM Encaps | [rg-mlkem-kem-encaps-910](rg-mlkem-kem-encaps-910.yaml) | [rg-mlkem-kem-encaps-950](rg-mlkem-kem-encaps-950.yaml) |
| ML-KEM KEM Decaps | [rg-mlkem-kem-decaps-910](rg-mlkem-kem-decaps-910.yaml) | [rg-mlkem-kem-decaps-950](rg-mlkem-kem-decaps-950.yaml) |
| ML-DSA KeyGen | [rg-mldsa-keygen-910](rg-mldsa-keygen-910.yaml) | [rg-mldsa-keygen-950](rg-mldsa-keygen-950.yaml) |
| ML-DSA Sign | [rg-mldsa-sign-910](rg-mldsa-sign-910.yaml) | [rg-mldsa-sign-950](rg-mldsa-sign-950.yaml) |
| ML-DSA Verify | [rg-mldsa-verify-910](rg-mldsa-verify-910.yaml) | [rg-mldsa-verify-950](rg-mldsa-verify-950.yaml) |
| SLH-DSA KeyGen | [rg-slhdsa-keygen-910](rg-slhdsa-keygen-910.yaml) | [rg-slhdsa-keygen-950](rg-slhdsa-keygen-950.yaml) |
| SLH-DSA Sign | [rg-slhdsa-sign-910](rg-slhdsa-sign-910.yaml) | [rg-slhdsa-sign-950](rg-slhdsa-sign-950.yaml) |
| SLH-DSA Verify | [rg-slhdsa-verify-910](rg-slhdsa-verify-910.yaml) | [rg-slhdsa-verify-950](rg-slhdsa-verify-950.yaml) |

## 专题推理（跨算子）

| 图 | 说明 |
|----|------|
| [rg-950-regtensor-single-op](rg-950-regtensor-single-op.yaml) · [viz](rg-950-regtensor-single-op.viz.html) | **单用例 MI=1 加速推理**：Encaps-768 例子；B/R/H 多路线；缓 Tag5T 整换 |
| 实验列表 · 过程 · KB | [`…实验列表.md`](../../notes/rg-950-regtensor-single-op-实验列表.md) · [`…实验过程设计.md`](../../notes/rg-950-regtensor-single-op-实验过程设计.md) · [`…-kb.md`](../../notes/rg-950-regtensor-single-op-kb.md)（每刀刷新 KB+本图） |
| [rg-950-cube-multicore-plan](rg-950-cube-multicore-plan.yaml) | **Cube MI=1 + 多核** 后续计划骨架 |
| Cube/多核实验计划 | [`rg-950-cube-multicore-实验计划.md`](../../notes/rg-950-cube-multicore-实验计划.md) |

## 平台优化知识库（RG 之上的推理主链）

算子图展开的是底层技术点；平台级「继承 / 分叉 / 单核下一刀」见：

- [`docs/specs/opt-knowledge/INDEX.md`](../opt-knowledge/INDEX.md)
- [`docs/notes/kb-pqc-opt-910B3.md`](../../notes/kb-pqc-opt-910B3.md)
- [`docs/notes/kb-pqc-opt-950PR.md`](../../notes/kb-pqc-opt-950PR.md)

**ML-DSA 单用例选型（2026-11-12）**：主看 AIV（MI=1）→ shard 辅助 → Cube 对照；见 `D-DSA-AIV-FIRST`。

## 与旧 `docs/rg-*.yaml` 关系

| 旧图 | 关系 |
|------|------|
| `docs/rg-ascendc-engineering.yaml` | **仍为**共享工程机制真理源 |
| `docs/rg-encrypt-*.yaml` / `docs/rg-mldsa*.yaml` / `docs/rg-slhdsa*.yaml` | 战役/参数组历史图；**优化技术主线改以本目录为准** |
| `docs/specs/capability-graph/rg-capability-base.yaml` | 能力闭包底座；不替代本目录算子优化图 |
"""
    (OUT / "INDEX.md").write_text(index, encoding="utf-8")
    print("wrote INDEX.md")


if __name__ == "__main__":
    main()
