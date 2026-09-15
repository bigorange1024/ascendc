# graph-tests/toys

> **角色**：测基本能力（握手 / GATE / 编解码等）的探针场；**不是** FIXED 交付，也**不是** history 归档候选。  
> Wave A 同步玩具 + 原 `bricks/` 编解码积木（2026-09-13 并入）。  
> 运营任务书（历史）：[`../history/encrypt-rebuild-ops/`](../history/encrypt-rebuild-ops/INDEX.md)。

## RB-T*（Wave A / 积木）

| 目录 | 刀 | 说明 |
|------|----|------|
| [`RB-T01-mix-ntt13-handshake/`](RB-T01-mix-ntt13-handshake/) | T01 | MIX flag1/3 最短握手 + 极轻 Cube + TRACE |
| [`RB-T02-gate-timing-wait4/`](RB-T02-gate-timing-wait4/) | T02 | MIX GATE：AIC 先 Wait(4) + 极轻 Cube + flag1/3 |
| [`RB-T03-ntt-gate-intt-bounded/`](RB-T03-ntt-gate-intt-bounded/) | T03 | MIX NTT(1/3)→GATE(4)→INTT(1/3复用) + 两段极轻 Cube |
| [`RB-T04-mu-embed/`](RB-T04-mu-embed/) | T04 | μ_embed / Decompress₁（原 bricks） |
| [`RB-T05-bytedecode12/`](RB-T05-bytedecode12/) | T05 | ByteDecode₁₂ 独立终态（原 bricks） |
| [`RB-T06-cipher-pack/`](RB-T06-cipher-pack/) | T06 | 密文 pack 壳 c₁‖c₂（1568B；原 bricks） |

## T01–T07（SIM toys）

| 刀 | 目录 | 状态 | 要点 |
|----|------|------|------|
| T01 | [`T01-mix-ntt13-handshake`](T01-mix-ntt13-handshake/) | **PASS** | 最短 1/3 |
| T02 | [`T02-prod-gate-timing`](T02-prod-gate-timing/) | **PASS** | 生产 GATE |
| T03 | [`T03-full-fsm-ntt-gate-intt`](T03-full-fsm-ntt-gate-intt/) | **PASS** | 全 FSM |
| T04 | [`T04-gate-volume-stress`](T04-gate-volume-stress/) | **PASS** | 假循环×10 → X14 |
| T05 | [`T05-multi-launch-rounds`](T05-multi-launch-rounds/) | **PASS** | 2×launch |
| T06 | [`T06-gate-real-brick`](T06-gate-real-brick/) | **PASS** | 真 Vec MAC |
| T07 | [`T07-sampling-then-fsm`](T07-sampling-then-fsm/) | **PASS** | SAMPLE 前置 |

**闸门（X15）**：同质 SIM toys 已穷尽。  
**继任（2026-09-07）**：见 [`../encrypt-rebuild-ops/`](../history/encrypt-rebuild-ops/INDEX.md) / cann-ntt·AIV 固定交付线；每刀用 cannbot skills。
