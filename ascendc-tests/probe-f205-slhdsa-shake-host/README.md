# probe-f205-slhdsa-shake-host

**角色：Host smoke（辅）** — liboqs `SLH_DSA_PURE_SHAKE_*` 交叉，无 AscendC kernel。

现行覆盖 **128s / 128f**。目录名不钉死参数组；扩参时改测试源即可，不必改目录。

```bash
bash ascendc-tests/probe-f205-slhdsa-shake-host/run.sh
```

设备侧主探针：[`../probe-f205-slhdsa-shake-device/`](../probe-f205-slhdsa-shake-device/)。

**旧名**：`probe-f205-slhdsa-shake-host`（2026-10-08 重命名）。
