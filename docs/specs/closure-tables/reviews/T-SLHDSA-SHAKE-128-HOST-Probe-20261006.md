# Stage-Gate Review — T-SLHDSA-SHAKE-128-HOST · Probe

| 项 | 值 |
|----|-----|
| CT | `docs/specs/closure-tables/T-SLHDSA-SHAKE-128-HOST.yaml` |
| 阶段 | Probe |
| 日期 | 2026-10-06 |
| Reviewer | Methodology Reviewer subagent `bc-b7cdb534-7d0a-5ca4-a89c-41619cfcbc1c` |
| 轮次 | r1 |
| verdict | **PASS**（1 minor） |

## 复跑

- `bash ascendc-tests/probe-f205-slhdsa-shake128-host/run.sh` → PASS（128s/128f · elapsed≈0.80s）
- `python3 thirdparty/reasoning-graph-skill/scripts/rg_validate.py --yaml docs/rg-slhdsa-shake128-host.yaml` → OK

## findings

| severity | id | detail |
|----------|-----|--------|
| minor | G1 | 初评时 `PENDING_CERT.md` 未登记三枚 `tests_ok` candidate；主 Agent 已补登记（retrospective · 勿催确认） |

## recommended_next

`Stop`

## summary

Host Probe 证据齐；`permit=DENIED`；未写 `examples/`；未升 Γ；liboqs Host golden 与 cannbot skipped 已披露。对本 Host \(T\) 收束合法。

## 续：AscendC Sign/Verify（2026-10-06）

同 CT 下主产物扩展：`probe-f205-slhdsa-shake128-keygen-device` 增加 `SLH_MODE=sign|verify`。
CPU golden PASS：128f/128s Sign（17088/7856）+ Verify accept。
Verify SIM PASS：128f tick **34962909** / wall≈7685s；128s tick **12299918** / wall≈3346s。
Sign SIM 未跑。`next=Stop` 不变。
