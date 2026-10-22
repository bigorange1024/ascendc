# 2026-10-22 · FIPS 205 KernelLaunch 编译面收口

## 做了什么

1. **编译面按 `F205_INTERNAL_OP` 裁剪**（36 树）  
   - SHAKE：`RunKeygen*`/`RunWots*`/`RunSign*`/`RunVerify*` 定义与 batch/serial 调度臂分别包进 OP 门闩  
   - SHA2：各 `Mode::Keygen|Wots|Sign|Verify` 块同理  
   - 保留原 shard 分支（SignAuth / VerifyWots / KeygenLeaf）
2. **Host 分层锚点**（仍 KernelLaunch，非 CANN `op_host`）  
   - `library/shared/f205_slhdsa_internal/host_layers.hpp`  
   - `main.cpp`：`[host_api]` / `[orch]` 注释；输入 / 精确 D2H / 标准输出打包按 OP 只留本算子一臂
3. 脚本：`scripts/fips205/patch_compile_face_strip.py`；静态检查已要求 `F205_FACE_*` 标记

## 自检（Cloud CPU，未开 NPU）

```bash
python3 scripts/fips205/check_internal_contract.py   # 36/36 PASS
```

| 用例 | 结果 |
|------|------|
| SHAKE-128f KeyGen / Sign / Verify accept | `[SUCCESS]` |
| SHAKE-128f Verify reject ×5 | `[OK]` |
| SHA2-128f KeyGen / Sign / Verify accept | `[SUCCESS]` |

日志：`/opt/cursor/artifacts/f205-face-*-cpu.log`

## 下一步（需开服务器 · 主人钉全测）

精确 D2H + 算子钉死 + 编译面裁剪后，**NPU 全矩阵 T_io 复测，不裁剪**：

- 36 格 × 三列（单核 / 旧编排 / 预构造图重放），每列 3 轮中位  
- 对外主数字 = **预构造图重放的 `T_io`**；`[graph_setup]` 单列；ΣTD 不对外当端到端  
- 用现有 lean runner；勿顺手开长 profiler 全矩阵

## 不做

- 进 CANN 算子目录 / FrameworkLaunch  
- 官方 ACVP（liboqs 对拍即可）
