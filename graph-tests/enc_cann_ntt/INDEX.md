# graph-tests/enc_cann_ntt

Encrypt **Host 多段编排 + 迁入 cann-ntt NTT** 试验场（ML-KEM-1024；主目标不卡死）。

| 文档 | 路径 |
|------|------|
| 能力清单 | [`docs/notes/Encrypt-cann-ntt-capability-inventory.md`](../../docs/notes/Encrypt-cann-ntt-capability-inventory.md) |
| 工作模式 | [`docs/notes/Encrypt-cann-ntt-workmode.md`](../../docs/notes/Encrypt-cann-ntt-workmode.md) |
| 知识库 | [`docs/notes/Encrypt-cann-ntt-kb.md`](../../docs/notes/Encrypt-cann-ntt-kb.md) |
| DAG | [`docs/rg-encrypt-cann-ntt.yaml`](../../docs/rg-encrypt-cann-ntt.yaml) |

| 刀 | 任务书 / 目录 | 状态 |
|----|----------------|------|
| EN01 | [EN01-TASK.md](EN01-TASK.md) → [`EN01-kem256-ntt-port/`](EN01-kem256-ntt-port/) | **PASS-NOHANG** |
| EN02 | [EN02-TASK.md](EN02-TASK.md) → [`EN02-ntt-intt-2launch/`](EN02-ntt-intt-2launch/) | **PASS-NOHANG** |
| EN03 | [EN03-TASK.md](EN03-TASK.md) → [`EN03-encrypt-host-skel/`](EN03-encrypt-host-skel/) | **PASS-NOHANG** |
| EN04 | [EN04-TASK.md](EN04-TASK.md) → [`EN04-matvec-realbrick/`](EN04-matvec-realbrick/) | **PASS-NOHANG** |
| EN05 | [EN05-TASK.md](EN05-TASK.md) → [`EN05-prep-sample-realbrick/`](EN05-prep-sample-realbrick/) | **PASS-NOHANG** |
| EN06 | [EN06-TASK.md](EN06-TASK.md) → [`EN06-pack-compress-realbrick/`](EN06-pack-compress-realbrick/) | **PASS-NOHANG** |
| EN07 | [EN07-TASK.md](EN07-TASK.md) → [`EN07-pipeline-wired/`](EN07-pipeline-wired/) | **PASS-NOHANG** |
| EN08 | [EN08-TASK.md](EN08-TASK.md) → [`EN08-wired-sticky-rounds/`](EN08-wired-sticky-rounds/) | **PASS-NOHANG** |
| EN09 | [EN09-TASK.md](EN09-TASK.md) → [`EN09-samplentt-device/`](EN09-samplentt-device/) | **PASS-NOHANG** |
| EN10 | [EN10-TASK.md](EN10-TASK.md) → NPU 跑 EN09 | **PASS-NOHANG**（910B3/dev4） |
| EN11 | [EN11-TASK.md](EN11-TASK.md) → NPU 连续多轮 EN09 | **PASS-NOHANG**（EN11e R=200 soft=0 hang=0） |
| EN12 | [EN12-TASK.md](EN12-TASK.md) → [`EN12-samplentt-sticky/`](EN12-samplentt-sticky/) | **PASS-NOHANG**（CPU+SIM sticky R=16；NPU sticky R=32/64；EN12d 加压） |
| EN13 | ~~原路径已迁出~~ → [`../frozen/frozen-EN13-encrypt-liboqs-cross/`](../frozen/frozen-EN13-encrypt-liboqs-cross/) | **FROZEN**（多 launch 接线否决为交付；见该目录 `FROZEN.md`） |
| EN14 | [EN14-TASK.md](EN14-TASK.md) → [`EN14-encrypt-cross-sticky/`](EN14-encrypt-cross-sticky/) | **PASS**（sticky R=8；每轮 c≡liboqs；SIM tick≈6455278） |
| EP01 | [EP01-TASK.md](EP01-TASK.md) → [`EP01-encaps-host-skel/`](EP01-encaps-host-skel/) | **PASS**（Host H/G 壳；c=1568 K=32） |
| EP02 | [EP02-TASK.md](EP02-TASK.md) → [`EP02-encaps-call-encrypt/`](EP02-encaps-call-encrypt/) | **PASS**（真调 Encrypt；自洽 c/K） |
| EP03 | [EP03-TASK.md](EP03-TASK.md) → [`EP03-encaps-device-hash/`](EP03-encaps-device-hash/) | **DEFERRED_HOST** |
| EP04 | [EP04-TASK.md](EP04-TASK.md) → [`EP04-encaps-liboqs-cross/`](EP04-encaps-liboqs-cross/) | **PASS**（c/K≡liboqs；SIM tick≈812819） |
| EP05 | [EP05-TASK.md](EP05-TASK.md) → [`EP05-encaps-sticky-sim/`](EP05-encaps-sticky-sim/) | **PASS**（sticky R=16；每轮 c/K≡liboqs；SIM tick≈12897130） |
| EN15 | — → [`EN15-encrypt-2launch/`](EN15-encrypt-2launch/) | **PASS**（历史对照 Host=**2**；cpu+SIM；c≡liboqs；tick≈898767） |
| EP06 | — → [`EP06-encaps-2launch/`](EP06-encaps-2launch/) | **PASS**（历史对照 Host=**2**；Host FO+Encrypt；c/K≡liboqs） |
| **EN16** | — → [`EN16-encrypt-1launch/`](EN16-encrypt-1launch/) | **★固定交付** Host=**1**；SIM c≡liboqs；**NPU×30 hang=0**；E2E≈573.8 µs |
| **EP07** | — → [`EP07-encaps-1launch/`](EP07-encaps-1launch/) | **★固定交付** Host=**1**；设备 FO+Decode+Encrypt；SIM c/K≡liboqs；**NPU×30 hang=0**；E2E≈606.3 µs |

**★ 固定版本（2026-09-13）**：本线 Encrypt/Encaps 交付形态 = **EN16 / EP07**（1 Host launch）。与 AIV 线 AE-E/AE-P 并列，见根 [`AGENT_HANDOFF.md`](../../AGENT_HANDOFF.md)。  
**SIM 里程碑**：EN01–EN09 齐套；EN12 sticky；EN13–EN14；EP01–EP05 — [`../history/enc-encaps-cann-ntt-sim/`](../history/enc-encaps-cann-ntt-sim/INDEX.md)。  
**历史 2-launch**：EN15/EP06 — [`../history/encrypt-encaps-low-launch/`](../history/encrypt-encaps-low-launch/INDEX.md)（旧门槛，非终点）。  
**1-launch 战役**：[`encrypt-encaps-1launch-sim/`](encrypt-encaps-1launch-sim/INDEX.md)。  
**NPU**：积木 EN10–EN12 不挂；**EN16/EP07 1launch NPU×30 不挂**（报告 `/opt/cursor/artifacts/1launch_npu_report_20260914/`）。  

**禁止**：抄 PKE/KEM 算子核；抄 frozen 内 hang/EN13 核当模板；未跑任务书要求的 sync_audit 声称完成。  
**已冻结**：[`../frozen/frozen-enc-related-hang-rewrite/`](../frozen/frozen-enc-related-hang-rewrite/) · [`../frozen/frozen-EN13-encrypt-liboqs-cross/`](../frozen/frozen-EN13-encrypt-liboqs-cross/)（禁使用/禁参考实现）。
