# FIPS 204 ML-DSA-87 参数卡（实验开局 · 未锁生产）

**状态**：**实验草案**（2026-09-25）— 用于 `formal-method` 检验；**未**经用户锁生产决议  
**目标本轮**：`T-MLDSA-87-KEYGEN`（仅 KeyGen 探针路径，非全三算子）  
**标准**：FIPS 204（ML-DSA）；参数组 **ML-DSA-87**（历史称 Dilithium5）  
**禁令**：禁零垫凑 \((k,\ell)\)；禁把 ML-KEM \(q=3329\) / Ops12 当本参数组算术；禁 Host 冒充设备 FO/SHAKE 主路径  

**闭包表**：[`docs/specs/closure-tables/T-MLDSA-87-KEYGEN.yaml`](closure-tables/T-MLDSA-87-KEYGEN.yaml)  
**Skill**：`.cursor/skills/formal-method/`

---

## 0. 本轮实验范围（Skill 检验）

| 项 | 锁定（本实验） |
|----|----------------|
| 参数组 | **仅 ML-DSA-87** |
| 算子 | **仅 KeyGen**（Sign/Verify 另开 CT） |
| 验收 \(\ell\) | **probe** → 目标 CPU+SIM 对拍（未达前 `PermitCode=DENIED`） |
| AI Core | **本实验锁 aiv-ntt**（单 AIV / `C-DSA-AIV-NTT`）；cube 旁路；细节进 customspec 后再锁 |
| golden | liboqs 或 FIPS 204 参考实现对拍（路径登记进 registry 后再写码） |

停问点：参数表数字若与你持有的 FIPS 204 文本不一致，**先改本卡**再继续 Probe。

---

## 1. 公共参数（全 ML-DSA 组）

| 符号 | 值 | 备注 |
|------|-----|------|
| \(n\) | 256 | 多项式次数 |
| \(q\) | **8380417** | 素数；**≠** ML-KEM 3329 |
| \(d\) | 13 | Power2Round |

---

## 2. ML-DSA-87 专用（FIPS 204 Table）

| 符号 | 值 | 备注 |
|------|-----|------|
| \((k,\ell)\) | **(8, 7)** | 真参数；**禁零垫** |
| \(\eta\) | 2 | 秘密多项式界 |
| \(\tau\) | 60 | SampleInBall 汉明重量 |
| \(\beta\) | \(\tau\cdot\eta=120\) | |
| \(\gamma_1\) | \(2^{19}\) | |
| \(\gamma_2\) | \((q-1)/32=261888\) | |
| \(\omega\) | 75 | hint 重量上界 |
| 安全类别 | 5（约） | 以 FIPS 204 正文为准 |

---

## 3. KeyGen 依赖直觉（须落图谱 id，见 CT）

完成设备 KeyGen 至少需要（逻辑，非抄 KEM）：

1. 参数卡（本文件）  
2. \(\mathbb{Z}_q\) 算术（\(q=8380417\)）  
3. Dilithium-NTT / INTT 契约（≠ Tag5T/ML-KEM）  
4. 设备 SHAKE/XOF（可**方法论**挂靠已证 `C-SHAKE-XOF`，实现须符合 DSA 域分离）  
5. 采样：\(\mathbf{s}_1,\mathbf{s}_2\) 等 KeyGen 所需分布  
6. 打包 pk/sk  
7. KeyGen 顶层编排（本 CT 的 \(T\)）

可挂靠已证 \(\Gamma\)（**不**等于算术已覆盖）：`C-SHAKE-XOF`、`C-KECCAK-F1600`、`C-BUILD-MODE`、`C-ACL-SESSION`、eng-anti-hang / `C-FAIL-FALSE-GREEN`、`C-PERF-CALIBER-SIGMA-US`、Forbidden `X-NO-*`。

---

## 4. I/O 草图（KeyGen · 待 customspec 精化）

| 项 | 草案 |
|----|------|
| 输入 | `seed`（或 ξ）按 FIPS 204 KeyGen |
| 输出 | `pk`, `sk` 字节串（长度按 ML-DSA-87） |
| 对拍 | 与 liboqs ML-DSA-87（或指定 ref）在相同 seed 下一致 |

`contract_declared`：本卡 + CT 已声明上述草图 → CT 可标 `contract_declared: true`；**精接口仍须 customspec** 后方可 Write。

---

## 5. 修订记录

| 日期 | 变更 |
|------|------|
| 2026-09-25 | 初稿：formal-method 实验 Expand / Probe 队首 |
| 2026-09-25 | SAMPLE：ExpandS η=2 Host 探针 `probe-f204-aiv-ntt-sample-keygen`（route=aiv-ntt） |
| 2026-09-25 | PACK + Host KEYGEN：ACVP ML-DSA-87×25；`M_probe=∅`；设备 SIM 另开 |
