# SELF_CONTAINED

- 源：`ascendc-tests/probe-f205-slhdsa-sha2-device` 一次性 vendor
- 库：`library/shared/sha2_kernel`（编译期 include）
- liboqs：优先 `thirdparty/`；否则本目录 `vendor_slh` + `vendor_oqs_inc`
- `MULTI_INST`：Host+入口偏移；meta@32 DataCopy 写出
