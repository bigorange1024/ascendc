# 2026-10-22 · FIPS 205 internal 接口契约与 Host 精确 I/O

## 做了什么

1. 新增共享契约 `library/shared/f205_slhdsa_internal/`（`params.hpp` / `host_io.hpp` / README）。
2. 36 个 stable Host：
   - 接入消息长度校验（超长拒绝、禁止截断）
   - NPU 回传改为仅标准输出（KeyGen=pk/sk，Sign=sig，Verify=ok）
   - `T_io` 注释标明：输入已在 NPU → 标准输出 Host 可读；不含构图
3. Verify：`VERIFY_TC=reject` 篡改签名期望 `0`；`verify_result.py` 接受 accept/reject。
4. 登记表：`docs/specs/fips205-slhdsa-internal-baseline-registry.md`。
5. 性能终表文案（当日 C.0；**现行表 9.1**）：明确对外只认端到端窗（现为 `T_pipe`）；ΣTD 不可作对外端到端；构图单列。

## 未做 / 债

- ~~设备 kernel 静默截断~~ → 见同日纪要 [算子拆分与禁止静默截断](2026-10-22-FIPS205-算子拆分与禁止静默截断.md)。
- ~~进 CANN 算子目录 / 正规 ACVP~~ → 主人钉不做；正确性以 **liboqs 对拍** 为准；交付保持 KernelLaunch。
- 未重跑全矩阵 NPU 性能；精确 D2H 后数字可能略降（尤其 KeyGen/Verify）。
- 可选：变长消息、错误输入矩阵（仍对拍 liboqs）。

## 自检

```bash
python3 scripts/fips205/check_internal_contract.py   # 36/36 PASS
```

CPU smoke（Cloud，补齐 `libascend_hal`/`libmmpa` 路径后）：

- SHAKE-128f KeyGen / Sign / Verify accept：`[SUCCESS]`
- SHAKE-128f Verify `VERIFY_TC=reject`：`[OK] verify reject ×1`
- 日志：`/opt/cursor/artifacts/f205-internal-*-cpu.log`

本轮未重跑 NPU 全矩阵；精确 D2H 后 KeyGen/Verify 的 `T_io` 可能略降，待上机复测。