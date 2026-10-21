# AGENT_HANDOFF

**日期**：2026-10-21  
**分支**：`main`  
**机时**：**不用了**

## ★ FIPS205（实现告一段落）

stable V1/V2 **不再开新刀**（除非点名）。  
文档债：**T-f205-impl-doc** — 后续文档化 / 方案介绍时补**实现原理 + 流程说明**（见 [`qa/TODO.md`](qa/TODO.md)）。

## ★ liboqs CPU 基准（主人钉死）

对外 **只认** `gcc -O3 -std=c11`（不加 `-march=native` / `-mavx*` / `-maes` / `-mno-*`）。  
理由：硬件 ISA 不一，普通 `-O3` 才配作可移植基准。  
对照口径：① **CPU 耗时** vs ΣTD → ② CPU cycles（`µs×2400`）→ ③ **op/s**（CPU=`f/C`；NPU=`10⁶/ΣTD`；列云端 2.4 GHz + 估 cuPQC 对照主频）。  
记档：`qa/pqc_operators_perf.md` §7/§8 表 C · `qa/2026-10/2026-10-20-liboqs单线程ref-vs-NPU-V2.md` · `AGENTS.md` §0.0。  
术语：吞吐单位 **op/s**；主机侧计时写 **耗时** / **CPU 耗时**（不用英译腔 wall-clock 说法）。

## ★ 下一刀

**T-f203-204-reuse-f205**：F203 第一性原理拆解已记 [`qa/2026-10/2026-10-21-FIPS203性能拆解-第一性原理.md`](qa/2026-10/2026-10-21-FIPS203性能拆解-第一性原理.md)（**不默认抄 F205 V2**）；F204 同法待补。开 Write 等点名。  
其余见 `qa/TODO.md`（含 **T-f205-impl-doc**）。
