# AGENT_HANDOFF

**日期**：2026-10-21  
**分支**：`main`  
**机时**：**不用了**

## ★ FIPS205

stable V1/V2 暂收口不变。

## ★ liboqs CPU 基准（主人钉死）

对外 **只认** `gcc -O3 -std=c11`（不加 `-march=native` / `-mavx*` / `-maes` / `-mno-*`）。  
理由：硬件 ISA 不一，普通 `-O3` 才配作可移植基准。  
记档：`qa/2026-10/2026-10-20-liboqs单线程ref-vs-NPU-V2.md` · `AGENTS.md` §0.0。

## ★ 下一刀

等主人点名。
