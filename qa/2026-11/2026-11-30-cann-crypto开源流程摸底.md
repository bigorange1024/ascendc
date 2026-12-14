# 2026-11-30 · cann/crypto 开源流程摸底（第一刀）

**状态**：调查稿（未提交任何上游代码）  
**目的**：先摸清把 **950 批处理算子**（本仓现版 **或** 第三方新代码）开到 CANN 密码仓的流程与要求；不预设必须上传本仓实现。  
**上游仓**：[`https://gitcode.com/cann/crypto`](https://gitcode.com/cann/crypto)（Crypto SIG；原 Gitee CANN 仓已迁 GitCode，Gitee 侧只读）

> **给执行开源的 Agent 的详细 playbook**（优先读这个）：  
> [`docs/engineering/cann-crypto开源操作指导.md`](../../docs/engineering/cann-crypto开源操作指导.md)

---

## 1. 仓是什么

| 项 | 内容 |
|----|------|
| 定位 | CANN 密码算子/算法库；面向批处理与设备驻留数据；Device Kernel 用 Ascend C |
| 分层 | 数学引擎 → 密码原语 → 算法服务（下层可跨算法族复用） |
| 已合入（公开新闻/README） | AES、Keccak-f、SHAKE、NTT（含 RNS / ML-KEM / ML-DSA 路径）、SM3、AICE 等 |
| 开发基线 | 文档写 CANN **9.0.0** 对齐；源码 tag 随 CANN 发行 |
| 本仓关系 | 本仓 `ascend950-tests` 批处理树 **≠** 上游交付形态；开源对象可能是第三方新树 |

---

## 2. 贡献门槛（从公开 MR / 文档索引归纳）

> 本机 `git clone https://gitcode.com/cann/crypto.git` 曾返回 **418**，完整 `CONTRIBUTING.md` 正文未落盘；以下来自仓首页 Guides、已合并 MR 正文与审批机器人输出。**下一刀**：有账号后拉仓核对原文。

| 要求 | 依据 / 含义 |
|------|-------------|
| **签署 CANN CLA** | MR 机器人：`All authors of the commits have signed the CLA`；未签无法合入 |
| **按 CONTRIBUTING 落位** | 首页 Guides：contribution workflow、code placement、deliverables、review rules；近期有「组件目录命名规则」合入 |
| **中英文文档同步** | 多份 MR 要求 README/build/test 中英成对修改 |
| **Host UT + 设备验证** | 典型路径：`build.sh --components=... -u --ophost`；设备侧 ST / 910B3 或声明基线的真机差分；纯文档改动可缩小范围但须写明 |
| **评审命令** | Committer 评论 `/lgtm`、`/approve`；机器人汇总 module approve |
| **CI / 预检** | pre-commit、OAT、diff check、merge check；部分流水线支持评论 `compile` 触发编译 |
| **合规自检清单** | 近期 MR 模板含：CLA、中英文档、提交者理解验证范围等勾选项 |
| **SIG 协作** | Crypto SIG 讨论群（仓页二维码）；贡献/评审问题可找管理员 |

**平台**：GitCode（AtomGit）上开 PR/MR；历史 Gitee 数据迁移见 [`cann/cann-agreements`](https://gitcode.com/cann/cann-agreements)。

---

## 3. 与「950 批处理开源」相关的待澄清问题

| # | 问题 | 为何重要 |
|---|------|----------|
| Q1 | 目标组件落在哪一层？（数学 NTT / 原语 / ML-KEM·ML-DSA 算法服务） | 决定目录与 API 形态 |
| Q2 | 开源对象是本仓批处理树、第三方新代码、还是对上游已有 NTT/KEM 路径的增量？ | 许可、作者、CLA 主体不同 |
| Q3 | Host API 是否必须对齐上游已有风格（stream、等长 batch、调用方管缓冲）？ | SM3 等已合入接口是「调用方管缓冲、库按序写回」 |
| Q4 | 验收平台：仅 910B3，还是必须含 950PR / CANN 9.1？ | 上游基线写 9.0.0；本仓 950 批处理在 9.1 |
| Q5 | 许可证与第三方代码再分发条款是否允许合入 Apache/CANN 许可树？ | 第三方新代码场景必审 |
| Q6 | 性能数字与 cuPQC 对照是否允许进仓 README？ | 口径与宣传边界 |
| Q7 | 本仓 stable-port 与 batch 分叉叙事如何对外裁剪？ | 避免把内部探针树当产品 API |

---

## 4. 建议工作分解（不绑定本仓代码）

1. **账号与 CLA**：GitCode 账号；完成 CANN CLA；确认机器人识别提交作者邮箱。  
2. **拉仓精读**：`CONTRIBUTING.md` / `CONTRIBUTING_en.md`、组件命名规则、已有 `algorithms/` 与 `math/ntt` 布局、测试分层（ut host / kernel / st）。  
3. **对标样例 MR**：选 1 个算法合入 MR（如 SM3 / NTT）做「最小可合入」清单：目录、CMake、中英文档、UT、设备 ST、PR 描述模板。  
4. **开源对象选型纪要**：本仓 vs 第三方；若第三方，列许可证与作者 CLA 路径。  
5. **差分方案**：若上游已有 NTT/KEM 碎片，写「增量 vs 新组件」决策表，再动手。  
6. **内部预审**：安全/合规（密钥材料、常量时间声明范围）、与本仓 `examples/stable` 的边界（禁把探针宏双模带出去）。

---

## 5. 非目标（本摸底阶段）

- 不上传本仓 `ascend950-tests` 批处理树  
- 不改上游、不开 MR  
- 不修改本仓 `.cursor/skills/`（skills 变更须用户当次确认）

---

## 6. 下一动作（需你拍板或给账号）

- [ ] 提供可拉 `gitcode.com/cann/crypto` 的凭据/网络，或贴 `CONTRIBUTING.md` 全文  
- [ ] 确认开源对象倾向：本仓裁剪 / 第三方新代码 / 仅流程预研  
- [ ] 指定联系人：Crypto SIG / 内部合规  

**跟踪建议**：可在 `qa/TODO.md` 增 P2 项 `T-cann-crypto-oss`（未写死，待你点头）。
