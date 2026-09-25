# probe-f204-aiv-ntt-keygen-host

**路线**：`T-MLDSA-87-KEYGEN` · **route=aiv-ntt**  
**能力**：`C-DSA87-KEYGEN`（Host KeyGen_internal）  
**范围**：固定 ξ → pk/sk；对拍 NIST ACVP ML-DSA-87（25 组）；并与 `C-DSA-PACK-KEY` unpack/repack 交叉  

自包含：`vendor/` = pqcrystals mldsa-87 算术孪生 + tiny_sha3 SHAKE；**禁**运行时链 liboqs。

```bash
bash run.sh
```

**非本波**：AscendC 设备 KeyGen / SIM（NTT 设备能力已由 `C-DSA-AIV-NTT` 单独证据）。
