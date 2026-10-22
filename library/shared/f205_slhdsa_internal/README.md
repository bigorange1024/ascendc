# f205_slhdsa_internal — FIPS 205 SLH-DSA internal 接口契约

## 范围

本目录定义 **KeyGen_internal / Sign_internal / Verify_internal** 的 Host 侧字节契约与校验。

- 对齐 FIPS 205 的 internal 算法，以及仓库 FIPS 204 `*_internal` 习惯。
- **不**实现外部 `slh_keygen` / `slh_sign`：NPU 侧没有可用随机源，随机种子 / `addrnd` 由 Host 提供。
- phase、编排 meta、最大签名垫片属于内部控制，不是用户算法 I/O。

## 用户可见 I/O

| 算子 | 输入 | 输出 |
|------|------|------|
| KeyGen_internal | `seeds.bin` = `SK.seed‖SK.prf‖PK.seed`，长 `3n` | `pk.bin`=`2n`，`sk.bin`=`4n` |
| Sign_internal | `sk.bin`=`4n`，`msg.bin`=`mlen`，`addrnd.bin`=`n` | `sig.bin`=固定签名长 |
| Verify_internal | `pk.bin`=`2n`，`msg.bin`=`mlen`，`sig.bin`=固定签名长 | `ok.bin`/`verify.bin`：4B LE，`1=accept`，`0=reject` |

`mlen` 当前实现上限 **32**。超过必须拒绝，禁止静默截断（Host + 设备兜底）。  
每个算子目录以 `F205_INTERNAL_OP` 钉死入口，不得再靠 `meta` mode 跨算子调用。

## 性能口径（对外）

| 口径 | 含义 | 能否对外发布为算子性能 |
|------|------|------------------------|
| 输入已在 NPU → 标准输出回到 Host 可读 | 含提交、全部 launch/调度/同步、以及**仅标准输出**的回传 | **是（主口径）** |
| 构图时间 | Model-RI / graph capture 一次性开销，单列 | 单列说明，不混进主口径 |
| Σ Task Duration（ΣTD） | profiler 设备任务时长之和 | **否**。只作设备计算分解；多 launch 时会漏掉 Host 提交与同步 |

调用方式（直接 launch / 异步多 launch / 图重放）必须输出逐字节相同结果；对外比较时写清调用方式与是否复用图。

## 正确性与交付边界（主人钉）

- Golden：**liboqs** `*_internal` 逐字节一致即可；不要求官方 ACVP/正规 KAT 包。
- 形态：本仓 **KernelLaunch**；不进 CANN 算子目录，不做 `op_host`→whl→`torch_npu`。
