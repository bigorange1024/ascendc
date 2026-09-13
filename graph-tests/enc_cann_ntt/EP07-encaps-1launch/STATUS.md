# EP07-encaps-1launch · STATUS

> 日期：2026-09-13  
> 结论：**PASS** — 全算法设备 AscendC（FO+Decode+Encrypt）；cpu+SIM；`host_launch_count=1`；c/K≡liboqs max=0

## 外形

| 阶段 | 内容 |
|------|------|
| Host | 仅 I/O：`ek_kem|m` + LUT → `c|K`；**无** H/G/Decode |
| 设备 | `enc_fused_1`：Phase0 FO(H/G)+ByteDecode₁₂+SampleNTT+CBD → SyncAll → L2 |

## 门禁

- Host launch = **1** ✓
- 输入仅 `ek_kem|m` + LUT；禁止预填 ρ/r/t̂/r ✓
- `c`/`K` vs liboqs max=0（cpu+SIM）✓
- 运行时路径无 Host tiny_sha3 ✓
