# AGENT_HANDOFF

**日期**：2026-10-21  
**分支**：`main`  
**机时**：**要用**（若继续补 F205 全矩阵 T_io）

## ★ FIPS205（实现告一段落）

stable V1/V2 **不再开新刀**（除非点名）。  
文档债：**T-f205-impl-doc**。  
**口径债（主人钉）**：**T-f205-orch-metric** — `T_io` 必须取非 profiler 运行，ΣTD 只取 profiler。SHAKE-128f 三算子 launch A/B 已完成：V2@N35 Model-RI 图重放中位 KeyGen/Sign/Verify = **1470/84030/4805 µs**，相对原同步编排 −38.39%/−3.30%/−31.56%，均 PASS。主人要求 SHAKE+SHA2 六参数 × 三算子完整补 T_io；尚未跑全矩阵。

## ★ liboqs CPU 基准（主人钉死）

对外 **只认** `gcc -O3 -std=c11`（不加 `-march=native` / `-mavx*` / `-maes` / `-mno-*`）。  
理由：硬件 ISA 不一，普通 `-O3` 才配作可移植基准。  
对照口径：① **CPU 耗时** vs ΣTD → ② CPU cycles（`µs×2400`）→ ③ **op/s**（CPU=`f/C`；NPU=`10⁶/ΣTD`；列云端 2.4 GHz + 估 cuPQC 对照主频）。  
记档：`qa/pqc_operators_perf.md` §7/§8 表 C · `qa/2026-10/2026-10-20-liboqs单线程ref-vs-NPU-V2.md` · `AGENTS.md` §0.0。  
术语：吞吐单位 **op/s**；主机侧计时写 **耗时** / **CPU 耗时**（不用英译腔 wall-clock 说法）。

## ★ 下一刀

**F203（T-f203-204-reuse-f205）**：主人钉 **Q1=Y · Q2 待分析**；延迟 = **T_io（input→output）** + ΣTD 分解，见纪要 §8.1。  
下一问 = **Q1 落地账**（分片后 **T_io** 能否↓，勿优化出一堆 launch）。开 Write 等点名。  
其余见 `qa/TODO.md`（含 **T-f205-orch-metric**）。
