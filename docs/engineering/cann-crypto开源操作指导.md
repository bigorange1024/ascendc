# cann/crypto 开源操作指导（给执行 Agent）

**读者**：后续负责把代码开源到 `cann/crypto` 的 Agent（或人）  
**权威上游**：[`https://gitcode.com/cann/crypto`](https://gitcode.com/cann/crypto)  
**社区总则**：[`https://gitcode.com/cann/community`](https://gitcode.com/cann/community)  
**配套摸底**：[`qa/2026-11/2026-11-30-cann-crypto开源流程摸底.md`](../qa/2026-11/2026-11-30-cann-crypto开源流程摸底.md)  
**本指导角色**：可执行 playbook。**仓库内当日 `CONTRIBUTING.md` / `CONTRIBUTING_en.md` 永远优先于本文**；开干第一件事是拉仓核对并 diff 本指导。

---

## 0. 任务边界（先读）

### 0.1 你可能拿到的输入

用户会指定其一（或组合）：

| 代号 | 含义 |
|------|------|
| **A. 本仓裁剪** | 从 `ascendc` 仓的 `ascend950-tests/probe-f203-*-batch-950` / `probe-f204-*-batch-950` 等抽出可开源子集 |
| **B. 第三方新代码** | 另一棵树/供应商交付；须先审许可证与作者 CLA |
| **C. 上游增量** | 在已有 `math/ntt`、`algorithms/...` 上补 API/路径，而不是新建整族 |

**未指定开源对象时：停。** 先问用户 A/B/C，禁止默认「把整个 ascend950-tests 推上去」。

### 0.2 硬禁止

1. **禁止**把本仓探针日记、`MULTI_INST` 宏双模、stable-port/batch 混表叙事原样开源。  
2. **禁止**未签 CLA 就开 PR。  
3. **禁止**大特性无 Issue 直接砸巨型 PR（非简单 bugfix 须先 Issue 方案讨论）。  
4. **禁止**只交中文或只交英文文档。  
5. **禁止**用本仓 950 `ops/s` 表冒充上游已有组件的性能承诺（除非用户明确要求且口径写清）。  
6. **禁止**在 PR 里塞密钥、内网地址、未授权第三方源码。  
7. **禁止**假设本指导已含完整 `CONTRIBUTING.md` 全文——必须以拉仓原文为准。

### 0.3 成功标准

- 上游存在：**关联 Issue** + **PR**，标签含 `cann-cla/yes`（或机器人明示 CLA 通过）。  
- CI：评论触发的 compile/门禁通过（或文档-only 按仓规则豁免并写明）。  
- 本地：目标组件 `build.sh` Host UT 通过；若改 Kernel/设备路径，须有设备 ST 记录（平台与 CANN 版本写死）。  
- 中英文档成对；公共 C ABI（若有）落在 `include/cann_crypto/`。  
- Committer 给出 `/lgtm` 与 `/approve` 后由机器人合入（或等价流程）。

---

## 1. 上游仓速览（执行前心智模型）

### 1.1 定位

- CANN 密码算子/算法库；**批处理 + 设备驻留数据**；Device Kernel = Ascend C。  
- 三层：`math/`（数学引擎）→ `primitives/`（原语）→ `algorithms/`（算法服务）。依赖只许向下。  
- 开发基线文档写 **CANN 9.0.0**；源码 tag 随 CANN 发行。`master` 未必匹配你机器上的 CANN。

### 1.2 目录（开源代码应落哪里）

```text
crypto/
├── include/cann_crypto/   # 稳定公共 C ABI（兼容承诺边界）
├── src/
│   ├── api/               # C ABI：校验、句柄、plan、分发
│   ├── core/              # 运行时：stream、workspace、dispatch
│   ├── math/              # 如 ntt（已有 ML-KEM/ML-DSA/RNS 路径）
│   ├── primitives/        # 如 aes、keccak；目录小写
│   └── algorithms/        # 如 hash/shake、cipher/aice；可嵌套
├── reference/             # 与 CANN 无关的纯 C 参考（差分正确性）
├── tests/ut/              # common / op_api / op_host / op_kernel
├── examples/              # 纯 C 调用样例
├── torch_extension/       # 可选；单独构建，默认不要绑进第一刀
└── build.sh               # 统一构建入口
```

**组件发现规则（README）**：在 `src/` 下递归找含 `CMakeLists.txt` 或 `setup.py` 的组件目录；新增组件**一般不必改** `build.sh`。  
**命名**：组件路径小写；可嵌套，例如 `src/algorithms/hash/shake`、`src/math/ntt`、`src/primitives/aes`。  
**组件内常见切分**（对标 AES/SHAKE/SM3 合入）：

| 子目录/文件 | 职责 |
|-------------|------|
| `op_host/` | Host 编排、launch、runtime |
| `op_kernel/` | `.asc` / Ascend C 内核 |
| `include` 或仓级 `include/cann_crypto/*.h` | 对外 C API |
| `docs/build.md` + `docs/build_en.md` | 构建与测试说明（中英） |
| `README.md` + `README_en.md` | 组件说明 |
| `tests/` 或仓级 `tests/ut/op_host|op_kernel` | UT；设备 ST 按组件文档 |

### 1.3 构建与测试入口（必须会用）

先：

```bash
source /usr/local/Ascend/cann-9.0.0/set_env.sh   # 按实装路径改
export ASCEND_CANN_PACKAGE_PATH="$ASCEND_HOME_PATH"
```

常用：

```bash
bash build.sh --pkg
bash build.sh --components=primitives/aes --pkg
bash build.sh --components=algorithms/hash/shake -u --ophost -j4
bash build.sh -u --ophost      # Host UT，可不需板卡
bash build.sh -u --opapi
bash build.sh -u --opkernel    # 需 CANN + ABI 兼容 GTest
bash build.sh --st             # 设备系统测试，需 Ascend
bash build.sh -h
```

多组件示例（来自上游 MR 说明）：

```bash
bash build.sh --components=primitives/AES,primitives/keccak,algorithms/hash/shake,math/ntt -u --ophost --st -j4
```

设备族：`ASCEND_COMPUTE_UNIT=ascend910b`（A2/910B 系）或 `ascend910_93`（A3）。以仓内文档为准。

---

## 2. 阶段 0 — 账号、CLA、拉仓（无此步禁止写码）

### 2.1 账号

1. 注册/登录 [GitCode](https://gitcode.com)。  
2. 配置 SSH 或 HTTPS 凭据，确保可 `git clone` / `git push` 到**你的 fork**。  
3. 本环境若出现 `418` / 克隆失败：换网络、登录态或镜像；**不要**用残缺镜像瞎改。

### 2.2 签署 CANN CLA（强制）

1. 打开社区仓说明：[`cann/community`](https://gitcode.com/cann/community) →「签署 CLA」→ 按其 **CLA 使用指南** 操作。  
2. 按贡献者身份选个人/企业 CLA。  
3. **Git 提交邮箱必须与 CLA 邮箱一致**：

```bash
git config user.name  "你的 GitCode 名"
git config user.email "签署CLA的邮箱"
```

4. PR 上应出现 `cann-cla/yes` 或机器人：`All authors of the commits have signed the CLA`。  
5. 若为 `cann-cla/no`：**停**，先完成签署，再继续。

### 2.3 拉上游并核对贡献原文

```bash
git clone https://gitcode.com/cann/crypto.git
cd crypto
# 建议：同时记下当前 commit / 与 CANN 版本匹配的 tag
git log -1 --oneline
```

**强制阅读并摘要进你的工作笔记**（路径以仓内为准）：

| 文件 | 用途 |
|------|------|
| `CONTRIBUTING.md` / `CONTRIBUTING_en.md` | 流程、落位、交付物、评审 |
| `README.md` / `README_en.md` | 构建、布局、基线 |
| `SECURITY.md` / `SECURITY_en.md` | 漏洞披露 |
| `LICENSE` | 再分发约束 |
| `OAT.xml` | 开源合规扫描配置（改文件时留意） |
| 目标层 README（`src/math/`、`src/algorithms/`…） | 层职责与禁止依赖 |

若原文与本指导冲突：**以原文为准**，并在 PR 描述里引用原文条款。

### 2.4 Fork 与分支

1. 在 GitCode 上 Fork `cann/crypto` 到你的命名空间。  
2. 本地：

```bash
git remote rename origin upstream   # 若直接 clone 的是官方
git remote add origin git@gitcode.com:<你>/<fork>.git
git fetch upstream
git checkout -b feat/<短名>-<日期> upstream/master
```

3. 分支名建议：`feat/mlkem-batch-host-api`、`feat/thirdparty-ntt-port` 等，一事一支。

---

## 3. 阶段 1 — 方案 Issue（大改必做）

### 3.1 何时必须先开 Issue

- 新功能、新公共 API、新组件目录、改数据流/launch 模型、引入新依赖、大规模重构。  
- **简单 bugfix / 纯文档笔误** 可直接小 PR，但仍建议关联 Issue。

### 3.2 Issue 应写清

1. **背景**：要解决的设备侧批处理场景（NPU 驻留 / CPU 扛不住规模）。  
2. **开源对象**：A/B/C；若 B，附许可证与作者列表。  
3. **落层建议**：`math/` vs `primitives/` vs `algorithms/`；是否复用已有 `math/ntt`。  
4. **API 草图**：C ABI 函数名、buffer 所有权、stream 同步语义（对标：调用方管缓冲、库按序写回、ACL stream）。  
5. **非目标**：不上 Torch、不合并本仓 stable-port、不上 950 专用内部宏。  
6. **验收计划**：Host UT 条数、设备 ST 平台（910B3 / A3）、CANN 版本。  
7. **风险**：与现有 NTT/KEM 路径重叠时如何增量而不是分叉重复。

等 SIG / Committer 在 Issue 上有正向信号后再堆代码。不确定就 @ Crypto SIG（仓页群或 committer 列表）。

---

## 4. 阶段 2 — 代码落位与改造清单

### 4.1 选型决策表（写进 Issue/PR）

| 问题 | 你的结论 |
|------|----------|
| 新建组件还是扩展 `math/ntt` / 已有 algorithms？ | |
| 公共头文件名？ | `include/cann_crypto/<name>.h` |
| Host/Kernel 是否已按 `op_host`/`op_kernel` 切开？ | |
| 是否需要 `reference/` 纯 C 差分？ | 正确性建议要 |
| Torch 是否第一刀？ | 默认否 |
| 目标 CANN / SoC？ | 默认文档基线 9.0.0 + 910B 系；950 若做须单独声明 |

### 4.2 从本仓（对象 A）移植时的清洗清单

本仓批处理树特点（见 `ascend950-tests/STRUCTURE.md`）：预编译 Host ELF、`runtime.tar.gz`、内部 tiling ABI、VF 头文件、与探针脚本耦合。

开源前必须：

1. **抽出**可编译的 Host 源 + Kernel 源 + 公共头；去掉仅服务本仓 harness 的脚本。  
2. **重写**构建为仓内 `CMakeLists.txt`，能被根 `build.sh --components=...` 发现。  
3. **换成**上游风格 C ABI（不要导出本仓 `pqc.py` / `LD_PRELOAD` 故事）。  
4. **删除**内网路径、本仓 qa 链接、未授权对照数据。  
5. **版权头**按上游文件年份/格式对齐（看邻组件）。  
6. **许可证**与上游 `LICENSE` 兼容；第三方片段按社区「片段引用指导」处理。

### 4.3 第三方代码（对象 B）额外门禁

1. 许可证全文入库路径与 `LICENSE` 兼容性结论（书面）。  
2. 每位 commit 作者是否已签 CLA（邮箱一致）。  
3. 是否需 squash / 重写历史以避免未授权作者。  
4. 安全：常量时间声明范围、侧信道免责与 `SECURITY.md` 一致。

### 4.4 文档交付物（缺一极易被打回）

每个新/改组件至少：

- `README.md` + `README_en.md`  
- `docs/build.md` + `docs/build_en.md`（Host 无板构建；设备构建；安装）  
- 若有 API：中英 API 说明或链到 `docs/` 索引  
- 根文档索引若需要入口，同步中英  
- 语言选择器/互链与现有组件一致（上游对 bilingual 很严）

### 4.5 测试交付物

| 层 | 命令倾向 | 何时必须 |
|----|----------|----------|
| Host UT (`--ophost`) | `build.sh --components=... -u --ophost` | 几乎总是 |
| op_api / op_kernel UT | 按改动层 | 改到对应层时 |
| Device ST (`--st`) | 真机 | 改 Kernel/launch/设备语义时 |
| `reference/` 差分 | 组件测试 | 新算法强烈建议 |
| 纯 C `examples/` | 移动安装后能跑 | 新公共 API 建议 |

在 PR 里写清：**平台、CANN 版本、驱动、通过条数、复现命令**。不要写「本地好像过了」。

---

## 5. 阶段 3 — 本地质量门禁（开 PR 前）

按顺序执行（有失败就停）：

```bash
# 1) 语法/空白
git diff --check
bash -n build.sh 2>/dev/null || true

# 2) pre-commit（仓内配置；含 codespell、OAT 等）
pre-commit run --all-files   # 或仅对变更文件；以仓文档为准

# 3) 组件 Host UT
bash build.sh --components=<你的组件路径> -u --ophost -j4

# 4) 若改设备路径
bash build.sh --components=<你的组件路径> --st -j4
# 或组件 README 中的 run.sh / CTest 流程
```

记录日志路径，摘要进 PR。  
若只有文档改动：明确写「未跑设备 ST；理由：文档-only」，并跑通适用的 pre-commit/OAT。

---

## 6. 阶段 4 — 提交、PR、CI、评审

### 6.1 Commit 规范

- 小步、可审查；避免把无关重构塞进功能 PR。  
- 标题风格对齐上游：`feat(sm3): ...` / `fix(ntt): ...` / `docs(aes): ...` / `refactor(shake): ...`。  
- **每个 commit 的 Author email 必须已签 CLA**。

### 6.2 推送并创建 PR

1. `git push -u origin HEAD`  
2. GitCode：源分支 = 你的 feat 分支，目标 = `cann/crypto` 的 `master`（或维护者指定分支）。  
3. 填写 PR 模板（见 §6.3）。  
4. 关联 Issue：`Fixes #N`。

### 6.3 PR 描述模板（按上游习惯）

```markdown
### 当前PR是否有AI参与
- [ ] 否
- [ ] 是
1. AI Agent 平台：
2. AI 模型：
3. Prompt 摘要：

### PR功能描述 / 为什么需要这个合入
（场景、方案、与现有 ntt/algorithms 的关系、非目标）

### 该PR关联的issue
Fixes #<n>

### 改动类型 / Change Type
- [ ] Bug 修复
- [ ] 新功能
- [ ] 性能优化
- [ ] 代码重构
- [ ] 文档更新
- [ ] 测试相关
- [ ] 其它

### 测试信息 / Testing
- Host UT：命令 + 结果
- Device ST：平台 / CANN / 驱动 / 命令 + 结果
- 文档-only 则声明未跑设备测试

### 检查清单 / Checklist
- [ ] 已签署 CANN CLA（提交邮箱一致）
- [ ] 已对照最新 CONTRIBUTING.md
- [ ] 中英文档已同步
- [ ] 无密钥/内网路径
- [ ] 组件目录命名符合仓规
- [ ] 未把本仓探针树/混表叙事带入
```

### 6.4 CI 与机器人命令

1. 等 CLA 检查变绿（`cann-cla/yes`）。  
2. 按机器人提示触发编译/门禁，常见为评论：

```text
/compile
```

或以仓机器人帮助里的命令为准（`compile` / `/compile` 等；正则曾收紧，勿用 `compile请重跑` 这类模糊评论）。  
3. 失败：读日志 → 修 → push → 必要时再 `/compile`。  
4. CI 通过后，在 Issue 留言请评审，例如：

```text
该 Issue 关联的 PR：<链接>，请尽快评审
```

5. Committer 评论 `/lgtm`、`/approve`（`/approve` 通常隐含合入意图）。  
6. 按意见改完后再请评审：

```text
该 Issue 关联的 PR：<链接>，已完成 PR 问题整改，请尽快评审
```

7. 标签齐全后由 `cann-robot` 合入；不要自行要求强推 master。

### 6.5 评审沟通要点

主动说明：

- API 所有权与同步语义；  
- 与已有 NTT/KEM 的复用关系；  
- 验证矩阵（Host/Device）；  
- AI 参与情况（上游 PR 常要求勾选）。

---

## 7. 针对「950 批处理算子」的专项建议

1. **先问清对象 A/B/C**；950 批处理在本仓是独立探针树，**不是**直接可 `git subtree` 的上游组件。  
2. 上游已有 **NTT（含 ML-KEM/ML-DSA 路径）** 与哈希原语：优先评估「算法服务层封装 + 复用 math/ntt」，避免再开一套重复蝶形。  
3. 公开 API 建议对齐已合入风格（例：SM3 的 `CannCryptoSm3`——调用方 ACL stream、等长 batch、调用方管缓冲）。  
4. 性能：若写 README，分开写「测量口径 = Host API 墙钟 / batch」，并标明 SoC 与 CANN；勿与 910 lean ΣTD 混写。  
5. 若用户要求「不一定上传现版」：默认走 **B 或 C**，把本仓仅作行为对照与测试向量来源。

---

## 8. 一页检查表（复制到工作笔记打勾）

**阶段 0**

- [ ] GitCode 可推送 fork  
- [ ] CLA 已签且邮箱一致  
- [ ] 已 clone 并精读 CONTRIBUTING/README/LICENSE  
- [ ] 开源对象 A/B/C 已由用户确认  

**阶段 1**

- [ ] Issue 已开且方案有正向反馈（大改）  

**阶段 2**

- [ ] 落层与目录命名确认  
- [ ] `op_host`/`op_kernel`/公共头清晰  
- [ ] 中英 README + build 成对  
- [ ] reference/examples/UT 计划落地  
- [ ] 许可证与版权头清理完成  

**阶段 3**

- [ ] `git diff --check` / pre-commit / OAT 通过  
- [ ] Host UT 通过并记录命令  
- [ ] 设备路径变更则 ST 通过并记录平台  

**阶段 4**

- [ ] PR 模板填全，`Fixes #`  
- [ ] `cann-cla/yes`  
- [ ] `/compile`（或等价）通过  
- [ ] `/lgtm` + `/approve`  
- [ ] 合入后更新用户侧跟踪（可选）  

---

## 9. 失败与升级

| 现象 | 动作 |
|------|------|
| 无法 clone（418 等） | 停；请用户提供可访问网络/账号；不要编造仓结构 |
| CLA 一直 no | 核对邮箱；重签；联系社区 FAQ |
| CI 误报 codecheck | 按 CONTRIBUTING：提交给 SIG 成员屏蔽 |
| 评审要求推翻 API | 回到 Issue 改方案，勿在 PR 上硬刚 |
| 与现有 ntt 功能重复 | 改为增量 PR 或关闭本 PR，避免双栈 |

---

## 10. 参考链接（执行时再打开核对）

| 资源 | URL |
|------|-----|
| 上游仓 | https://gitcode.com/cann/crypto |
| 社区（CLA/行为准则） | https://gitcode.com/cann/community |
| GitCode 贡献工作流 | https://gitcode.com/cann/community/blob/master/contributor/gitcode-workflow.md |
| 平台迁移说明 | https://gitcode.com/cann/cann-agreements |
| 本仓批处理结构 | `ascend950-tests/STRUCTURE.md` |
| 本仓批处理性能口径 | `ascend950-tests/PERF-950PR-2026-11-02.md` |

---

## 11. 维护

- 上游 CONTRIBUTING 变更后：开小 PR 更新本指导，或在文首加「已核对 commit」。  
- 本指导**不**替代上游原文；发现冲突只改本指导，不臆造上游规则。
