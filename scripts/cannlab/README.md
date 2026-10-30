# scripts/cannlab — GitCode CANNLab 远程驱动

与 HiDevLab（`scripts/hidevlab/`）**分开**。仓库地图：[`../README.md`](../README.md)。

**入口文档**：[`docs/engineering/CANNLab接入与远程驱动.md`](../../docs/engineering/CANNLab接入与远程驱动.md) · 根 [`AGENTS.md`](../../AGENTS.md) §0。

## 主路径（勿另开平行包装）

```bash
# Cursor 侧，CANNLab 已 bootstrap
bash scripts/cannlab/sync_then_run_from_agent.sh          # 默认 dsa-then-kem
bash scripts/cannlab/sync_then_run_from_agent.sh dsa-shard # 多核单用例分片 T_io
bash scripts/cannlab/sync_repo_via_bundle.sh               # 仅同步
```

| 文件 | 作用 |
|------|------|
| `lib_ssh.sh` · `which_npu.sh` | SSH / SOCKS / 选机 |
| `agent_bootstrap.sh` · `agent_watchdog.sh` | 远端入网、空闲停机 |
| `agent_link_keepalive.sh` | **默认拒绝**（省卡时） |
| `sync_repo_via_bundle.sh` · `sync_then_run_from_agent.sh` | tip 同步 + 交测 |
| `remote_job.sh` | 远端作业 |
| `kem_*fullchip*` · `dsa87_stable_incubating_multi_inst_npu.sh` · `stable_ops12_*` | 现行 payload |
| `mldsa_shard_single_inst_npu.sh` | F204 多核单用例分片 · T_io + lean（包装 hidevlab） |
| `run_mldsa_liboqs_rt_from_agent.sh` | ML-DSA liboqs RT |

`JOB=`：`dsa-then-kem` · `dsa-mi` · `dsa-shard` · `fullchip` · `fullchip-ae-cube`。

**铁律**：远端禁止 `git pull`；测完禁止挂 keepalive。旧 probe / graph-tests / WireV2 A/B 脚本已删（2026-10-08）。
