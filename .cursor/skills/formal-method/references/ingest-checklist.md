# W0–W7 入库扫描清单

按顺序扫；重建全图时 **每一波都要有节点或显式 `meta.coverage_gaps`**。

## W0 · Schema / 空图可校验

- [ ] `docs/specs/capability-graph/SCHEMA.md` 与 `graph.yaml` `meta.schema_version` 一致  
- [ ] `scripts/cg_validate.py` 可对空/现行图跑通  

## W1 · shared 积木（`library/shared/`）

- [ ] `f203_mod_q` · `shake_xof_kernel` · `keccak_f1600_kernel` · `f203_byte_codec`  
- [ ] `f203_unified_round` · `fips203_host_rng` · `fips203_se_sample` · `f203_kem_ref` · `acl_session`  
- [ ] `ascendc_build_mode.hpp`  

## W2 · Ops12 stable

- [ ] `examples/stable/ml-kem/{1024,768,512}/{cube-ntt,aiv-ntt}/` 六算子  
- [ ] 证据：各目录 STATUS / INDEX；NPU 见 `qa/active_metrics_summary.md` B2/B2s  

## W3 · 优化实践（定稿 notes）

- [ ] NTT 契约 / 2s1e UB 融合 / ByteEncode prefetch / CBD / Compress 统一整数 / prep 双 AIV / Pipe 细同步 / 少 launch  

## W4 · 防卡死

- [ ] `docs/specs/reasoning-graphs/rg-ascendc-engineering.yaml` 机制提炼  
- [ ] `docs/specs/reasoning-graphs/rg-encrypt-cann-ntt.yaml` · `rg-encrypt-aiv-vector.yaml`  
- [ ] `docs/history/reasoning-graphs/*` hang / SoftSync / cannbot-rebuild 结论型节点  
- [ ] MIX 反卡死 notes  

## W5 · 失败 / Forbidden

- [ ] NTT-Matmul 废弃 · frozen 禁抄 · 假绿阶梯 · l18 未读 trace 禁改 FSM · 零垫禁令  

## W6 · 性能

- [ ] `qa/active_metrics_summary.md`（Σus / ops/s 口径）  
- [ ] `docs/history/perf/round_003_pke_decrypt_1launch/`（scalar/wait 主导）  
- [ ] 概况笔记中的瓶颈结论（作 inference 型能力/事实）  

## W7 · 工具

- [ ] `.cursor/skills/*`（含本 formal-method）  
- [ ] cannbot-skills ops（路径存在才 `tests_ok`）  
- [ ] AscendC API 查阅索引 · runtime_env / CANNLab 文档  
- [ ] reasoning-graph 校验脚本（若 thirdparty 缺失则 candidate + 缺口）  
