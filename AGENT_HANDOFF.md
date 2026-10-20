# AGENT_HANDOFF

**日期**：2026-10-20  
**分支**：`main` · tip `24dffc34`  
**机时**：**不用了**（stable WOTS_PK 接线+文档齐；无新 NPU lean）

## ★ 本轮

1. stable Sign-128f 补测：未接线 ON≈OFF；接线后 **397818→352134 µs（−11.5%）**  
2. 扩展接线：SHAKE-**128f/128s** × KeyGen/Sign/Verify → `XmssNode`←`WotsPkChainsFillBatch`；**NPU 默认 ON**（`d98ac900`）  
3. 192/256：仅 `kLen` + 注释（默认仍关）  
4. qa：`…stable-Sign-WOTS_PK批补测.md` · `2026-10-09` 最优路径 **NPU 附录**（SIM 结论不推翻）（`1eb2f80a`）  
5. CPU twin WOTS_PK=1：128f KeyGen / 128s Sign / 128f Verify **PASS**×5

## ★ 下一刀（可选）

- 192/256 WOTS_PK 批路径（n≠16）  
- `SLH_SIGN_AUTH_SHARD` → stable  
- A+B（WOTS_PK + auth shard）同机

## ★ 机时纪律

首句「要用 / 不用了」。测完禁 keepalive。
