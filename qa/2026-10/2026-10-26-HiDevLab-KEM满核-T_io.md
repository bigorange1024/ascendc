# 2026-10-26 · HiDevLab KEM §4 满核 T_io

关键字：**KEM fullchip** · **T_io** · Cube KeyGen N20 CORR_FAIL · 33/36 PASS

## 结果摘要

- AIV 满核：18/18 PASS
- Cube Encaps/Decaps 满核：12/12 PASS
- Cube KeyGen N=20：3/3 **正确性 FAIL**（inst0 OK，其余对拍失败）；日志仍有 `[T_io]`（512=768 / 768=935 / 1024=1190 µs），表内标 †
- TSV：[`tsv-kem-fullchip-tio-20261026.tsv`](tsv-kem-fullchip-tio-20261026.tsv)

## 环境债

- 远端缺 `file(1)` / apt 破损 → 用 `ENSURE_LIBOQS=0` + 已编 aarch64 `liboqs_kem_ref`
- `gen_data` REPO `parents[5]` 修复见 tip `c1a064d4`
