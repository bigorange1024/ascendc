# 2026-11-02 · HiDevLab 950PR 批处理真机（glibc 阻塞复验）

**机**：`ts_ip=100.107.12.124` · `hidevlab-npu` · Ascend950PR Health OK · CANN 9.1.0  
**OS**：Ubuntu 22.04.5 · **glibc 2.35**（无 docker/podman）  
**同步**：禁止 git pull；rsync 经 SOCKS 对大包不稳；已 lean 同步 KEM 探针 + `scripts/ascend950`；DSA `_common` 经 SSH base64 补齐。

## 结果

| 项 | 结果 |
|----|------|
| 连通 | `HIDEVLAB_HOST=100.107.12.124` CONNECT_OK（hostname 不稳时用 IP） |
| KEM `prepare-one encaps 768` | **PREPARED** |
| KEM Host `ldd` / `pqc.py test B=8` | **FAILED** · `GLIBC_2.38` not found · `__isoc23_strtol` |
| NPU 正确性/性能矩阵 | **未跑**（Host 起不来） |
| DSA 完整矩阵 | **未跑**（同 Host glibc；远端大树同步不完整） |

证据：`/opt/cursor/artifacts/hidevlab-950-kem-direct-*.log` · `hidevlab-950-connect-20261102b.log`

## 结论

**不是**编排/`pqc.py`/设备 `.so` 问题；预编译 Host 与当前 DevEnv glibc 不匹配。  
解阻：换 **Ubuntu ≥24.04 / glibc≥2.38** 镜像，或上游发 **22.04 重编** Host ELF + `.a`。
