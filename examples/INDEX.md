# examples — 算子计算说明索引

**本 INDEX 的重点**：说明 `examples/` 下**每个子目录在算什么**（数学语义、数据类型与规模、工程角色）。运行方式见各目录 `run.sh`。

---

**自包含**（2026-06-29）：活跃 example 与探针同约束——除 `library/shared` 外不得跨目录引用源码；KeyGen 生产禁止 Host 辅助密码计算。见 [用例自包含与设备全链约束.md](../docs/engineering/用例自包含与设备全链约束.md)。

## 分层

| 路径 | 角色 |
|------|------|
| [incubating/](incubating/INDEX.md) | 研究中：`exp-<简述>/`；预研代码**只写这里** |
| [stable/](stable/INDEX.md) | 定型：`stable-<简述>-vN/`（**2026-09-17**：ml-kem-1024 Ops12 双路线 12× `stable-*`；旧六算子见 history/frozen） |
| [history/](history/INDEX.md) | **闲置归档**：曾绿、无已知卡死、路线退役（如 1024 KeyGen） |
| [frozen/](frozen/INDEX.md) | **不可再用**：`frozen-*`；卡死未根因 / 否决路线；**禁止抄码** |
| [../ascendc-tests/](../ascendc-tests/INDEX.md) | 平台功能探针（本轮 **未**动） |
| [../graph-tests/](../graph-tests/INDEX.md) | Ops12 FIXED 对照入口（与 stable 并行；非编译依赖） |

### 参数组嵌套（2026-09-17）

| 树 | 路径 |
|----|------|
| **定型交付** | `examples/stable/ml-kem/ml-kem-1024/{cube-ntt,aiv-ntt}/stable-*` — Ops12 12 算子 |
| 预研残留 | `examples/incubating/ml-kem/ml-kem-1024/` — Ops12 exp + stage1/stage3/compress 积木 |
| 闲置 | [`history/`](history/INDEX.md) — 1024 KeyGen · `history-exp-sepolyvec8-ntt-k8` |
| 冻结 | [`frozen/frozen-*-mlkem-1024-enc-decaps/`](frozen/frozen-stable-mlkem-1024-enc-decaps/FROZEN.md) · [`frozen-exp-fips203-mlkem-pke-alg13-16171820-2s1e-k4/`](frozen/frozen-exp-fips203-mlkem-pke-alg13-16171820-2s1e-k4/FROZEN.md) · 768/512 incubating |

---

## 子目录与计算内容

见 [incubating/INDEX.md](incubating/INDEX.md)、[stable/INDEX.md](stable/INDEX.md)、[history/INDEX.md](history/INDEX.md)、[frozen/INDEX.md](frozen/INDEX.md)。

### 已迁出（摘要）

| 去向 | 内容 |
|------|------|
| history | `stable/exp` **PKE KeyGen + KEM KeyGen** k4 |
| frozen | `stable/exp` **Encrypt / Decrypt / Encaps / Decaps(+ct)** k4；以及 768/512 incubating 整包 |

---

## 维护

新增 `exp-*` 或 `stable-*` → 更新对应参数组 `INDEX.md`。关闭路线 → `history/`（闲置）或 `frozen/`（不可用），并写 `HISTORY.md` / `FROZEN.md`。
