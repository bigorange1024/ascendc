# 2026-10-03 — ML-DSA cube Sign 波 · 44 探针

## 关键字

**C-DSA44-SIGN-CUBE** · `sig_fused_1` · 禁 aiv-ntt · CPU ACVP PASS · SyncAll 拒采环

## 决策 / 结果

- 新建 `ascendc-tests/probe-f204-cube-sign-device-44/`：1-launch MIX、CubeNTT/INTT（fwd/inv LUT）、γ₂=/88、σ=2420。
- **CPU**：ACVP ML-DSA-44 internal det tg8 tc106（mlen=8192）σ 对拍 PASS（`bash run.sh -r cpu` · wall≈92s）。
- **SIM**：未跑（pending）。
- 踩坑：拒采环若在 z/w0/hint 检查后中途 `continue`，CPU 孪生上 GM `ctrl` 跨核读不一致 → SyncAll 卡死。改为每轮固定跑完全部 Cube 相位，仅轮末统一读 ctrl。
- Cube 相前 `ZeroUserWorkspace`；DCCI 承 KeyGen `kg_fused_1`。
- 设计：`docs/notes/F204-ML-DSA-cube-Sign-波与44探针设计.md`。

## 证据

- `/opt/cursor/artifacts/cube_sign44_cpu_runsh.log`
- `/opt/cursor/artifacts/cube_sign44_cpu_fixed.log`
