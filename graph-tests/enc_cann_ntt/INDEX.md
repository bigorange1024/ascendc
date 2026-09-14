# enc_cann_ntt — cann-ntt Encrypt / Encaps · FIXED

> **活跃交付**：仅 **EN16 / EP07**（Host launch=1）。  
> **中间积木** EN01–EN15 / EP01–EP06 已迁 [`../history/enc_cann_ntt-bricks/`](../history/enc_cann_ntt-bricks/INDEX.md)。  
> **1-launch 战役文档**（保留）：[`encrypt-encaps-1launch-sim/`](encrypt-encaps-1launch-sim/INDEX.md)

| 文档 | 路径 |
|------|------|
| 能力清单 | [`docs/notes/Encrypt-cann-ntt-capability-inventory.md`](../../docs/notes/Encrypt-cann-ntt-capability-inventory.md) |
| 工作模式 | [`docs/notes/Encrypt-cann-ntt-workmode.md`](../../docs/notes/Encrypt-cann-ntt-workmode.md) |
| 知识库 | [`docs/notes/Encrypt-cann-ntt-kb.md`](../../docs/notes/Encrypt-cann-ntt-kb.md) |
| DAG | [`docs/rg-encrypt-cann-ntt.yaml`](../../docs/rg-encrypt-cann-ntt.yaml) |

| 刀 | 目录 | 状态 |
|----|------|------|
| **EN16** | [`EN16-encrypt-1launch/`](EN16-encrypt-1launch/) | **★FIXED** Host=1；SIM c≡liboqs；**NPU×30 hang=0** |
| **EP07** | [`EP07-encaps-1launch/`](EP07-encaps-1launch/) | **★FIXED** Host=1；设备 FO+Decode+Encrypt；SIM c/K≡liboqs；**NPU×30 hang=0** |

并列 AIV 线：[`../aiv-kem-vector-sim/`](../aiv-kem-vector-sim/INDEX.md)（AE-E / AE-P）。  
EN13 否决线：[`../frozen/frozen-EN13-encrypt-liboqs-cross/`](../frozen/frozen-EN13-encrypt-liboqs-cross/)。
