# FIPS 205 SLH-DSA · internal 接口登记表

**状态**：草案定稿（2026-10-22）  
**范围**：`KeyGen_internal` / `Sign_internal` / `Verify_internal`  
**共享契约**：[`library/shared/f205_slhdsa_internal/`](../../library/shared/f205_slhdsa_internal/)

## 1. 为何只做 internal

NPU 当前没有可调用的合格随机源。因此：

- KeyGen 输入由 Host 提供 `SK.seed‖SK.prf‖PK.seed`
- Sign 输入由 Host 提供 `addrnd`
- **不**宣称实现 FIPS 205 外部 `slh_keygen` / 带 context 的 `slh_sign` / `slh_verify`

这与仓库 FIPS 204 `Sign_internal` / `Verify_internal` 边界一致。

## 2. 用户可见 I/O

| 算子 | 输入 | 输出 | golden 来源 |
|------|------|------|-------------|
| KeyGen_internal | `seeds.bin`=`3n` | `pk.bin`=`2n`，`sk.bin`=`4n` | liboqs `slh_keygen_internal` |
| Sign_internal | `sk.bin`=`4n`，`msg.bin`，`addrnd.bin`=`n` | `sig.bin`=固定签名长 | liboqs `slh_sign_internal` |
| Verify_internal | `pk.bin`=`2n`，`msg.bin`，`sig.bin` | `ok.bin`/`verify.bin`：4B LE，`1=accept`/`0=reject` | liboqs `slh_verify_internal` |

消息长度上限当前实现为 **32** 字节；越界 **Host 与设备均拒绝**，禁止静默截断。  
- Sign 拒绝：`meta` 中 `sig_len=0`，Host 判 FAIL  
- Verify 拒绝：`ok=0`  
phase / 编排 meta / 最大签名垫片不是用户 I/O。

每个 stable 目录用 `F205_INTERNAL_OP` 钉死单一算子（KeyGen=0 / Sign=2 / Verify=3）；`run.sh` 拒绝跨算子 `SLH_MODE`。

## 3. 参数组

SHAKE / SHA2 × {128s,128f,192s,192f,256s,256f}；字节尺寸见 `f205_slhdsa_internal/params.hpp`。

## 4. 正确性门禁

- 合法路径：PK/SK 或签名与 **liboqs** 逐字节对拍；Verify accept=`1`
- 拒绝路径：`VERIFY_TC=reject` 篡改签名，期望 `0`
- **KAT 口径**：不搞官方 ACVP/正规向量包；以 liboqs `*_internal` 为 golden 即够
- **交付形态**：本仓 KernelLaunch（`main`/`run.sh`）；**不**进 CANN 算子目录 / FrameworkLaunch `op_host`/`op_kernel`
- **编译面**：`F205_INTERNAL_OP` 裁掉无关 `Run*`/mode 臂；Host 分层见 `host_layers.hpp`
- **待测**：精确 D2H 后 NPU 全矩阵 T_io（开服务器后跑）
- 可选后续：变长消息、错误公钥/错误消息矩阵（仍对拍 liboqs 语义即可）

## 5. 性能发布口径

| 口径 | 对外？ |
|------|--------|
| 输入已在 NPU → 标准输出回到 Host 可读（含提交/launch/同步/仅标准输出回传） | **是，主口径** |
| 构图时间 | 单列，不混进主口径 |
| Σ Task Duration | **否**；仅设备分解 |
