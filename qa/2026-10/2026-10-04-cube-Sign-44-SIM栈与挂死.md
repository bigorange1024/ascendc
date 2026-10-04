# 2026-10-04 — cube Sign-44 · SIM 栈修复与运行挂死

## 关键字

**栈 49288>32768** · `noinline`+ODR · `kUserWsSlots` · ExpandA 缓存 · SIM 挂死 · kappa=3

## 决策 / 结果

- **栈**：`sig_fused_1` AIV 帧超限。采用 (1) GM `kWsTmp*`/`kWsA`；(2) `inline __attribute__((noinline))` 拆帧且 AIC/AIV 合并不撞；(3) `kUserWsSlots=24` Host 预清零槽池。
- **CPU**：ACVP tc106 仍 **PASS**（kappa=3 · wall≈93s；槽池后 memset 较大时≈261s）。
- **SIM build**：栈错消失，可链出 `ascendc_kernels_bbit`。
- **SIM run**：预算 3600/7200/14400 均 **exit 124**、无 `sig.bin`。诊断 `kMaxRejectIters=1`（7 墙）仍 3600s 超时 → **挂死**（非单纯 19 墙偏慢）。对照 keygen-44 SIM ~355s/2 墙。
- **曾试仅清 sync**：空转 >15ks，否决。整区逐字节清零亦否决。
- Cloud `/opt/cursor/artifacts` fuse 本环境不可写（size 0）；证据落 `probe-f204-cube-sign-device-44/_artifacts/` 与 STATUS。

## 下一刀

裁剪 fuse 定位挂点（Unpack+1×Cube / 对标 KeyGen 墙）；或查抬 AIV stack-size 后恢复 inline 墙。

## 证据

- `ascendc-tests/probe-f204-cube-sign-device-44/STATUS.md`
- `ascendc-tests/probe-f204-cube-sign-device-44/_artifacts/` · `sim_maxrej1_timeout_pane.txt`
