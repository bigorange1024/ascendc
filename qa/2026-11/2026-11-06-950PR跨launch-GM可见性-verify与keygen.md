# 2026-11-06 — 950PR 跨 launch GM 可见性（verify a-shard / keygen POLY）

关键字：**CopyWordsToGm** · **StorePolyToGm** · DSA_VERIFY_A_SHARD · DSA_KEYGEN_POLY_SHARD · Ascend950PR

## 背景

Sign a-shard 已在 `3adcc3de` 修过：标量 `__gm__` / `CopyLocalToGm` 在 Host 多 launch 之间对下一 kernel 不可见。

同机确认（HiDevLab `100.107.12.124`，旧二进制）：

- verify-65 `DSA_VERIFY_A_SHARD=1 MULTI_INST=16` → `ok mismatch got=1 exp=0`
- keygen-65 `DSA_KEYGEN_POLY_SHARD=1 DSA_KEYGEN_PREP_SHARD=1 MULTI_INST=16` → `pk/sk mismatch`

## 结论

对 verify a-shard / keygen row-shard（POLY）套用与 Sign 相同模式：跨 launch 落盘一律 `CopyWordsToGm`（`StorePolyToGm` / seed mat 打包）。

## 范围

`ascend950-tests/.../ml-dsa-{44,65,87}/aiv-ntt-shard/` 下：

- `stable-fips204-mldsa-verify-aiv-ntt-*-a-shard`
- `stable-fips204-mldsa-keygen-aiv-ntt-*-row-shard`

## 验收（本机已跑，未 push）

| 用例 | 命令要点 | 结果 |
|------|----------|------|
| verify 44/65/87 | `DSA_VERIFY_A_SHARD=1 MULTI_INST=16` NPU 950PR | PASS accept |
| verify 44/65/87 spot | `A_SHARD=1 MULTI_INST=1` | PASS |
| keygen 44/65/87 | `POLY_SHARD=1 PREP_SHARD=1 MULTI_INST=16` | PASS pk/sk |
