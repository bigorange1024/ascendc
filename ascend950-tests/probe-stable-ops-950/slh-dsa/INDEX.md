# examples/stable/slh-dsa — FIPS 205 SLH-DSA 定型

**路线**：AIV-only。SHAKE / SHA2 × {128s,128f,192s,192f,256s,256f} × **KeyGen_internal / Sign_internal / Verify_internal**。

| 族 | 参数组 | 路径 |
|----|--------|------|
| SHAKE | 128s/f · 192s/f · 256s/f | [shake/](shake/) |
| SHA2 | 128s/f · 192s/f · 256s/f | [sha2/](sha2/) |

**接口契约**：[`library/shared/f205_slhdsa_internal/`](../../library/shared/f205_slhdsa_internal/) · 登记表 [`docs/specs/fips205-slhdsa-internal-baseline-registry.md`](../../docs/specs/fips205-slhdsa-internal-baseline-registry.md)。  
仅 internal（Host 提供种子/`addrnd`）；消息超长拒绝；性能对外口径见登记表 §5。

晋级源：`examples/incubating/slh-dsa/`。计划：[docs/notes/F205-SLH-DSA-stable直落计划.md](../../docs/notes/F205-SLH-DSA-stable直落计划.md)。
