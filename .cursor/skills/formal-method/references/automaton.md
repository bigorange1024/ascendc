# 作业自动机（合法转移）

形式：配置 \(\langle q,\mathrm{CT}\rangle\)；动作 \(a\in\Sigma\)；仅当侧条件成立才允许 \(\delta(q,a)\)。

## 状态

| \(q\) | 含义 |
|-------|------|
| `Init` | 无合格 CT |
| `Expand` | 正在/已交 CT |
| `Probe` | 补缺中（\(M\neq\emptyset\)） |
| `Certify` | 证据齐，待用户确认入 \(\Gamma\) |
| `Write` | PermitCode=GRANTED，可写 examples（仍要 customspec） |
| `Dirty` | 证书作废传播中 |
| `Stop` | 收窄 \(T\) 或阻塞待人 |

## 转移规则（操作推理）

**Expand**

\[
\frac{T,\mathcal{C},\ell\text{ 已声明}\quad G,\Gamma\text{ 取自 CG}}
{\mathsf{Init}\xrightarrow{\mathsf{Expand}}\mathsf{Expand},\ \mathrm{CT}\leftarrow\mathrm{BuildClosureTable}}
\]

**Probe**（有界）

\[
\frac{M\neq\emptyset\quad c=\mathsf{head}(\mathrm{MinimalFill}(M))\quad p\in\mathrm{fill\_whitelist}}
{\mathsf{Expand}|\mathsf{Probe}\xrightarrow{\mathsf{Probe}(c,p)}\mathsf{Probe}}
\]

禁止：\(p\notin\mathrm{fill\_whitelist}\)；或实现顶层算子冒充补缺。

**Certify**

\[
\frac{\text{evidence 齐}\quad tests\_ok\text{ 可论证}}
{\mathsf{Probe}\xrightarrow{\mathsf{Certify}}\mathsf{Certify},\ \text{写入 PENDING_CERT}}
\]

入 \(\Gamma\) **须用户确认**（formal-method Γ 纪律）。

**Write**

\[
\frac{\mathrm{PermitCode}(\mathrm{CT})=\mathsf{GRANTED}\quad \exists\ \texttt{*-customspec.*}}
{\mathsf{Certify}|\mathsf{Expand}\xrightarrow{\mathsf{Write}}\mathsf{Write}}
\]

**Dirty**

\[
\frac{u\in\Gamma\text{ 的证据/接口变更}}
{*\xrightarrow{\mathsf{Dirty}}\mathsf{Dirty},\ \mathrm{downstreams}(u)\notin\Gamma}
\]

## 非法转移 = 幻觉

- 无 CT 写 `examples/` 内核  
- \(M\neq\emptyset\) 却 `Write`  
- 引用 `Forbidden` 模板  
- 动作 \(\notin\mathsf{Next}(\mathrm{CT})\)  
- 脑补未入库顶点进 \(\mathrm{Dep}^*\)  
