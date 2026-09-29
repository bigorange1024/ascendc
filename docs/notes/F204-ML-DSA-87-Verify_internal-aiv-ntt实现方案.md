# F204 ML-DSA-87 · Verify_internal aiv-ntt 实现方案（探针级）

**关联**：[`F204-ML-DSA-87-Verify_internal-边界与查缺.md`](F204-ML-DSA-87-Verify_internal-边界与查缺.md) · CT `T-MLDSA-87-VERIFY`  
**非目标**：incubating / stable / examples / 升 Γ / 满核

---

## 1. I/O 契约（设备）

| 方向 | 对象 | 字节（87） | 谁写 |
|------|------|------------|------|
| in | `pk` | 2592 | Host |
| in | `σ` | 4627 | Host |
| in | `M'`（或 pre‖M 展平；本波 **prelen=0**，仅 M'） | 变长，Host 定长缓冲+len | Host |
| out | `ok`（u8 / int：0=accept，非0=reject） | 1–4 | Device |

启动时输入齐；禁中途喂 Â/μ。

---

## 2. 复用清单（代码级）

| 积木 | 路径 | Verify 用法 |
|------|------|-------------|
| pk unpack | `library/shared/f204_pack_key/` | `unpack_pk` → ρ, t1 |
| sig unpack | `library/shared/f204_pack_sig/` | `unpack_sig` → c̃, z, h |
| UseHint / pack_w1 | `library/shared/f204_rounding/` · pack_sig | 重构 w1 |
| SampleInBall | `f204_sample_in_ball` | c←c̃ |
| ExpandA | `f204_expand_a` | Â |
| NTT/INTT | Sign/KeyGen device Gather | NTT(z), NTT(c), NTT(t1≪d), INTT(w) |
| SHAKE | 既有 ProcessInline / tiny_sha3（Host） | tr、μ、c̃' |

Sign **不**复用：ExpandMask、rejection 环、skDecode、MakeHint 主路径。

---

## 3. Host（V1）

目录：`ascendc-tests/probe-f204-aiv-ntt-verify-host/`（镜像 sign-host）

- vendor：`crypto_sign_verify_internal`（keygen-host vendor 树）  
- 向量：ACVP SigVer（或 Sign 向量自签再验）；含 **reject** 负例至少 1 条  
- shared API：`library/shared/f204_verify_internal/` 薄封装  

---

## 4. Device（V2→V3）

目录：`ascendc-tests/probe-f204-aiv-ntt-verify-device/`

建议核内阶段：

1. unpack + ‖z‖∞  
2. `tr←H(pk)`；`μ←H(tr‖M')`  
3. ExpandA + NTT(z)；点积 Âz  
4. NTT(c)；t1≪d；NTT(t1)；ĉ◦t̂1；w←INTT(Âz−…)  
5. UseHint；w1Encode；`c̃'←H(μ‖w1)`；比较  

调优刀（正确性后）：Gather NTT/INTT 嵌；Â 按行 on-the-fly（省 56KiB 常驻）vs 预展开权衡；
INTT 出口融 Caddq+UseHint（Sign Wire V2 同构）；禁独立 Poly RoundTrip；点积不重开。

### V3 / V3b / V3c 判决（SIM e2e）

| 路径 | Total tick | 相对 E2 | 判决 |
|------|------------|---------|------|
| scalar（E0） | 5477495 | +8.21% | 基线 |
| Gather only（E1） | 5156544 | +1.87% | ADOPT→被 E2 取代 |
| +UseHint fuse（E2） | **5061929** | — | **综合最优默认** |
| pw_v2b（E3） | 5527864 | +9.20% | REJECT |
| pw_v2a（E4） | 5937990 | +17.31% | REJECT |
| pack_w1 vec（E5） | 5183805 | +2.41% | REJECT |
| chknorm vec（E6） | 5116388 | +1.08% | REJECT |
| ExpandA pre（E7） | 6109336 | +20.69% | REJECT |

详见 [`F204-ML-DSA-87-Verify_internal-单核优化SIM矩阵.md`](F204-ML-DSA-87-Verify_internal-单核优化SIM矩阵.md)。

---

## 5. 假绿门禁

- unpack_sig 失败必须 reject（非法 hint）  
- 负例：篡改 σ 一字节 → Device/Host 均 reject  
- 正例：与 Sign Device 同种子产 σ 再验 accept  
- 禁止只报「哈希绿」不跑 unpack/范数
