# FEEDBACK FHE-NTT-01

## 结果摘要
- outcome: PASS
- one_liner: N=65536、q=134348801 的 Host 数学 NTT/INTT 四条向量都回到原系数，正变换端点在 [0,q)；本机没有 950 / CANN 9.1，设备核尚未开始。

## 对图谱的影响
| node_id | effect | evidence_path |
|---|---|---|
| F-MATH-ORACLE | 锁定素数上已有独立 Host 对照：端点在 [0,q)，正变换等于 2N 次本原单位根的奇数幂求值，INTT 回到原系数。节点正文仍由主控维护。 | ascend950-tests/test_fhe/scripts/host_math_ntt_intt.py |

## 实际改动
- 新增 `ascend950-tests/test_fhe/scripts/host_math_ntt_intt.py`。环为 Z_q[X]/(X^N+1)。正变换先乘 ψ^j，再做以 ω=ψ^2 为根的自然序循环 NTT，得到 a(ψ^{2i+1})。逆变换的蝶形只用 ω^{-1}；写出系数时乘 N^{-1} 与 ψ^{-j}。
- ψ 取最小底数：底数 3，ψ = 35143866，ω = 84885587，N^{-1} = 134346751。
- 四条向量：全 0；下标 0 为 ⌊q/2⌋=67174400、其余 0；下标 1 为 q-1=134348800、其余 0；种子 20261215 的随机系数。任务书没有锁定这两个下标。
- 新增本文件。白名单外的路径没有写入。

## 命令与关键日志
在 `ascend950-tests/test_fhe` 下：

```text
python3 -u scripts/host_math_ntt_intt.py
EXIT:0
```

```text
python=3.12.3
参数 N=65536 q=134348801 素数=是 2^27<q<2^28=是 2N整除(q-1)=是
2N次本原单位根 psi=35143866 底数=3 psi^N≡-1 psi^(2N)≡1 omega=psi^2=84885587
N^{-1}=134346751 乘在逆变换写出时；蝶形只使用 omega 或 omega^{-1}，不乘 N^{-1}
向量 one_half：下标 0 = 67174400，其余 0；向量 one_q_minus_one：下标 1 = 134348800，其余 0；向量 random：种子 20261215
random 首尾系数 a[0]=95667346 a[1]=32283844 a[65535]=13202559
[PASS] 往返相同 向量=all_zero 正变换范围=[0,q) 定义核对=65536/65536 逆变换不一致数=0 用时=0.202s
[PASS] 往返相同 向量=one_half 正变换范围=[0,q) 定义核对=65536/65536 逆变换不一致数=0 用时=0.225s
[PASS] 往返相同 向量=one_q_minus_one 正变换范围=[0,q) 定义核对=65536/65536 逆变换不一致数=0 用时=0.225s
[PASS] 往返相同 向量=random 正变换范围=[0,q) 定义核对=24/24 逆变换不一致数=0 用时=0.486s
四条向量往返全部相同：all_zero one_half one_q_minus_one random
```

全 0、one_half、one_q_minus_one 的正变换与奇数幂定义做了全部 65536 点核对。random 的正变换抽查 24 个自然序下标；四条的逆变换都与输入逐系数比较。

950 / CANN 9.1 探测（只记录，没有改走 910B）：

```text
which npu-smi
exit:1
command -v npu-smi
exit:1
npu-smi info
npu-smi: command not found
exit:127

ls -la "$HOME/Ascend"
ascend_cann_install.info
ascend-toolkit -> latest -> /home/ubuntu/Ascend/cann -> /home/ubuntu/Ascend/cann-9.0.0
cann-9.0.0/
exit:0

cat "$HOME/Ascend/ascend_cann_install.info"
Install_Path=/home/ubuntu/Ascend
Toolkit_InstallPath=/home/ubuntu/Ascend/cann-9.0.0

"$HOME/Ascend/cann-9.0.0/share/info/runtime/version.info"
Version=9.0.0
version_dir=cann
timestamp=20260428_134817545

ls /usr/local/Ascend /opt/Ascend
No such file or directory
exit:2

ls /dev/davinci* /dev/devmm_svm
No such file or directory
```

## 意外发现
- 任务书的 `related_nodes` 写的是 `F-MATH-ORACLE`。该 id 在 `docs/graphs/rg-fhe-ckks-bootstrap-950.yaml`，不在本刀 `graph` 字段指向的 `docs/graphs/rg-fhe-paper-repro-950.yaml`。两份 yaml 都没有改。
- 本机有 CANN 9.0.0（`~/Ascend/cann-9.0.0`），没有 CANN 9.1，没有 `npu-smi`，没有 davinci 设备节点。
- 纯 Python 的 65536 点对照大约 1.3 秒跑完四条向量，可以当后续设备核的端点参照反复调用。

## 建议下一刀
在带 950 与 CANN 9.1 的环境写 RegTensor NTT/INTT，端点对照本脚本的自然序输出。设备核尚未开始。ψ 用同一条规则（阶为 2N 的最小底数幂，当前是 35143866），N^{-1} 仍在逆变换写出时乘。本机这份 9.0.0 不要拿来冒充 950 通过。
