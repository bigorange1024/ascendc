# Ntt

## 支持的产品型号

- Atlas A2 训练系列产品/Atlas A2 推理系列产品。

## 功能说明

`Ntt` 实现前向 Number Theoretic Transform（NTT）。通用 RNS 路径保留 4-digit BAT；
ML-KEM 专用路径使用 2-digit BAT，ML-DSA 专用路径使用 3-digit BAT。算子以 `int32`
多项式系数为输入，使用调用侧提供的 BAT 编译矩阵和四步 twiddle 表，在 AI Core 上输出同布局的
`int32` NTT 结果。

输入 `x` 的最后一维表示 NTT 长度 `N`。当输入为三维或更高维时，第一维默认解释为 RNS 通道数；
也可以通过 `rns_channels` 或 `q_list` 属性指定。

## 算子原型

```text
Ntt(x, matrix_phase1, matrix_phase2, twiddle_phase12) -> y
```

## 输入说明


| 参数              | 类型    | 说明                                                                     |
| ------------------- | --------- | -------------------------------------------------------------------------- |
| `x`               | `int32` | 输入多项式系数，最后一维为`N`。                                          |
| `matrix_phase1`   | `int8`  | phase1 的 BAT 矩阵，调用侧需按 B1Nz tiling 预打包后展平传入。            |
| `matrix_phase2`   | `int8`  | phase2 的 BAT 矩阵，调用侧需按 B1Nz tiling 预打包后展平传入。            |
| `twiddle_phase12` | `int32` | 四步 NTT 的 phase1/phase2 twiddle 表。非四步场景每个 RNS 通道 1 个元素。 |

## 属性说明


| 属性            | 类型      | 默认值    | 说明                                                |
| ----------------- | ----------- | ----------- | ----------------------------------------------------- |
| `block_dim`     | `int`     | `10`      | 每个并行 RNS 通道使用的逻辑 AIC block 数。         |
| `sub_bench`     | `int`     | `64`      | 子 NTT 批大小，仅支持`16`、`32`、`64`、`128`。      |
| `channel_block` | `int`     | `1`       | 单次并行处理的 RNS 通道数，仅支持`1`、`2`、`4`；实际并行通道数不超过`rns_channels`。 |
| `q`             | `int`     | `8380417` | 未传`q_list` 时使用的默认模数。                     |
| `g`             | `int`     | `10`      | 未传`g_list` 时记录的默认原根。                     |
| `logp`          | `int`     | `0`       | RNS 参数记录字段。                                  |
| `rns_channels`  | `int`     | `0`       | RNS 通道数；`0` 表示从 `q_list` 或输入 shape 推导。 |
| `q_list`        | `ListInt` | `{}`      | 多 RNS 通道模数列表。                               |
| `g_list`        | `ListInt` | `{}`      | 多 RNS 通道原根列表；非空时长度需与`q_list` 一致。  |

## 约束

- `N` 必须为 2 的幂且不大于 `65536`。
- 子 NTT kernel 长度不大于 `256`。
- 未传 `q_list` 时，`q` 必须小于 `2^28`，并满足 `q = 1 mod N`。
- 传入 `q_list` 时，列表元素必须小于 `2^28`，并分别满足 `q = 1 mod N`。
- 未传 `q_list` 时，`g` 必须位于 `(1, q)` 内；`g_list` 非空时，每个元素必须位于对应
  `q_list` 通道的模数范围内。
- `matrix_phase1`、`matrix_phase2`、`twiddle_phase12` 需与 `N`、RNS 通道数和四步分解参数匹配。
- 实际启动 AIC 数为 `block_dim * min(channel_block, rns_channels)`，且不得超过`16`。
- RNS 通道按 `channel_block` 分组：组内通道并行，组间顺序执行。各通道使用独立的输入、输出、
  模数、BAT 矩阵和 twiddle；临时 workspace 在不同通道组之间复用。
- 数据生成脚本产出的 raw BAT dense 矩阵不能直接作为 `matrix_phase1`/`matrix_phase2` 输入；需要先转换为
  AscendC Matmul 使用的 B1Nz tile 布局。

## 测试资产

`tests/ut/op_kernel/ntt_data/gen_data.py` 来自原始 `SOTA-4digits-RNS` 工程的数据生成脚本，可生成输入、
多阶段矩阵、twiddle 表和 bit-exact golden。`tests/ut/op_kernel/ntt_data/compare_data.py` 用于 `int32`
逐元素比对。

## 交付验收

### 验收范围

本目录使用同一个 `op_kernel/ntt.cpp` 和标准 ACLNN 调用路径完成以下三项验收：


| 验收项       | 固定参数                                                         | 正确性要求                                                         | 性能要求                                         |
| -------------- | ------------------------------------------------------------------ | -------------------------------------------------------------------- | -------------------------------------------------- |
| ML-KEM NTT   | `N=256`、`q=3329`、`blockDim=16`、`subBench=16`、`batch=4096`    | 与独立 golden 逐元素一致；覆盖 ML-KEM-512/768/1024 共用的 NTT 参数 | 相对 liboqs AVX2 和 FasterNTT AVX2 均不低于 6 倍 |
| ML-DSA NTT   | `N=256`、`q=8380417`、`blockDim=16`、`subBench=16`、`batch=4096` | 与独立 golden 模`q` 一致；覆盖 ML-DSA-44/65/87 共用的 NTT 参数     | 相对 liboqs AVX2 和 FasterNTT AVX2 均不低于 6 倍 |
| 通用 RNS NTT | `N=65536`、`logN=16`、`logP=200`、`blockDim=16`、`channelBlock=1`、`subBench=16` | 与 bit-exact golden 一致                                           | 无性能门限                                       |

PQC 路径不使用 four-step。ML-KEM 使用两个 7-bit digit，并利用奇偶系数互不混合的结构将
BAT 矩阵乘数量从 16 次降为 4 次；ML-DSA 使用三个平衡 int8 digit，将矩阵乘数量从 16 次降为
9 次。每个流水线 tile 处理 16 个多项式，AIC:AIV 固定为 1:2。

### 验收命令

验收脚本默认使用仿真实现

```bash
# ML-KEM：4096 个多项式
ACCEPT_BATCH=4096 \
  bash experimental/math/ntt/scripts/kem_entry.sh

# ML-DSA：4096 个多项式
ACCEPT_BATCH=4096 \
  bash experimental/math/ntt/scripts/dsa_entry.sh

# RNS：N=2^16，logP=200
bash experimental/math/ntt/scripts/rns_entry.sh
```

RNS 正式验收仍覆盖 8 个 28-bit RNS 通道和全部 524,288 个输出系数。脚本固定使用
`blockDim=16、channelBlock=1`，即每次由 16 个 AIC 共同处理一个 RNS 通道，8 个通道在同一次
kernel 内依次执行；`subBench=16` 使每阶段的 256 个子 NTT 正好分配到 16 个 AIC。任务 TOML
证据和最终正确性比对均保留。

验收入口会复用与当前 `op_kernel`/host 源码一致的已安装 Ntt 包，避免每次重复编译；需要强制
重编译算子包时设置 `ACCEPT_FORCE_REBUILD=1`。ACLNN example 只定向编译 `test_aclnn_ntt.cpp`，
不再为 simulator 验收重新配置整个仓库。

在 NPU 服务器上可先验证正式包能够编译：

```bash
bash experimental/math/ntt/scripts/run_npu_server.sh build \
  --soc ascend910b --jobs 16 --vendor custom
bash experimental/math/ntt/scripts/run_npu_server.sh install \
  --soc ascend910b --vendor custom
```

### 性能实测

当前源码在 Ascend910B1 Simulator、`batch=4096` 下的结果如下：


| 指标                |          ML-KEM |             ML-DSA |
| --------------------- | ----------------: | -------------------: |
| 参数                | `N=256, q=3329` | `N=256, q=8380417` |
| 运行时长            |    156352 cycle |       343902 cycle |
| NPU cycle/多项式    |       38.171875 |          83.960449 |
| 相对 liboqs AVX2    |        6.022 倍 |          10.058 倍 |
| 相对 FasterNTT AVX2 |       81.657 倍 |          37.125 倍 |
