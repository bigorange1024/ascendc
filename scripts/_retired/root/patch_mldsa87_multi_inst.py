#!/usr/bin/env python3
"""为 incubating ML-DSA-87 aiv-ntt 三算子注入 MULTI_INST（仅 entry+Host+scripts）。

业务核 KeyGenInternal / SignInternal / VerifyInternal 保持不动。
默认 MULTI_INST=1；N 核：MULTI_INST=N bash run.sh（不再改 AscendC 业务）。
"""
from __future__ import annotations

import pathlib
import re
import textwrap

REPO = pathlib.Path(__file__).resolve().parents[1]
BASE = REPO / "examples/incubating/ml-dsa/ml-dsa-87/aiv-ntt"


def patch_file(path: pathlib.Path, old: str, new: str, *, required: bool = True) -> None:
    text = path.read_text()
    if old not in text:
        if required:
            raise SystemExit(f"FAIL: pattern not found in {path}:\n---\n{old[:200]}\n---")
        return
    path.write_text(text.replace(old, new, 1))
    print(f"patched: {path}")


def ensure_run_sh_multi_inst(run_sh: pathlib.Path) -> None:
    text = run_sh.read_text()
    if "MULTI_INST" in text and 'export MULTI_INST=' in text:
        print(f"run.sh already has MULTI_INST: {run_sh}")
        return
    # After KEYGEN_MEM / similar defaults
    insert = 'export MULTI_INST="${MULTI_INST:-1}"\n'
    if "export KEYGEN_MEM=" in text:
        text = text.replace("export KEYGEN_MEM=\"${KEYGEN_MEM:-gm}\"\n",
                            "export KEYGEN_MEM=\"${KEYGEN_MEM:-gm}\"\n" + insert, 1)
    elif "export SIGN_NTT=" in text:
        text = text.replace(text[text.find("export SIGN_NTT="):].split("\n")[0] + "\n",
                            text[text.find("export SIGN_NTT="):].split("\n")[0] + "\n" + insert, 1)
    elif "export VERIFY_NTT=" in text:
        text = text.replace(text[text.find("export VERIFY_NTT="):].split("\n")[0] + "\n",
                            text[text.find("export VERIFY_NTT="):].split("\n")[0] + "\n" + insert, 1)
    else:
        text = text.replace("set -euo pipefail\n", "set -euo pipefail\n" + insert, 1)
    # Echo MULTI_INST in the SOC line
    text = text.replace(
        'echo "SOC=${SOC_VERSION} RUN_MODE=${RUN_MODE}',
        'echo "SOC=${SOC_VERSION} RUN_MODE=${RUN_MODE} MULTI_INST=${MULTI_INST}',
        1,
    )
    # Header comment
    if "MULTI_INST" not in text.split("\n")[2]:
        lines = text.split("\n")
        lines.insert(2, "# MULTI_INST=N → blockDim=N；每 AIV 一份完整用例；默认 1；满卡建议 ≤40")
        text = "\n".join(lines)
    run_sh.write_text(text)
    print(f"run.sh MULTI_INST: {run_sh}")


# ---------------------------------------------------------------------------
# KeyGen
# ---------------------------------------------------------------------------
def patch_keygen() -> None:
    d = BASE / "exp-fips204-mldsa-keygen-aiv-ntt-87"
    # gm entry
    gm = d / "aiv_mldsa_keygen_gm.cpp"
    gm.write_text(
        textwrap.dedent(
            """\
            /**
             * @file aiv_mldsa_keygen_gm.cpp
             * @brief GM workspace · Gather aiv-ntt KeyGen 核入口（主路径）。
             *
             * MULTI_INST：Host blockDim=N / nInst=N；AIV[bid] 跑第 bid 份完整 KeyGen。
             * 业务核 KeyGenInternal 不因 N 改写——仅本入口按 bid 步进 I/O。
             */
            #include "dsa_gm_keygen.hpp"
            #include "aiv_ntt_engine.hpp"
            #include "params.hpp"

            extern "C" __global__ __aicore__ void aiv_mldsa_keygen_gm(GM_ADDR seed, GM_ADDR pk,
                                                                      GM_ADDR sk, GM_ADDR workspace,
                                                                      uint32_t nInst)
            {
                KERNEL_TASK_TYPE_DEFAULT(KERNEL_TYPE_AIV_ONLY);
                const int32_t bid = static_cast<int32_t>(AscendC::GetBlockIdx());
                if (bid < 0 || static_cast<uint32_t>(bid) >= nInst) {
                    return;
                }
                const uint32_t u = static_cast<uint32_t>(bid);
                // per-instance 步进（v1：workspace 含各自 NTT LUT）
                GM_ADDR seedI = seed + u * mldsa87_device::kSeedBytes;
                GM_ADDR pkI = pk + u * mldsa87_device::kPublicKeyBytes;
                GM_ADDR skI = sk + u * mldsa87_device::kSecretKeyBytes;
                GM_ADDR wsI = workspace + u * mldsa87_device::kWorkspaceBytes;

                __gm__ int32_t *ws = reinterpret_cast<__gm__ int32_t *>(wsI);
                mldsa87_device::MlDsaAivNttEngine ntt;
                ntt.Init(reinterpret_cast<GM_ADDR>(ws + mldsa87_device::kWsAivRoots),
                         reinterpret_cast<GM_ADDR>(ws + mldsa87_device::kWsAivMap),
                         reinterpret_cast<GM_ADDR>(ws + mldsa87_device::kWsAivInttRoots),
                         reinterpret_cast<GM_ADDR>(ws + mldsa87_device::kWsAivInttScale),
                         reinterpret_cast<GM_ADDR>(ws + mldsa87_device::kWsAivInttMap));
                mldsa87_device::KeygenNttOps ops{};
                ops.ntt = &ntt;
                ops.scratch = ws + mldsa87_device::kWsScratch;
                mldsa87_device::KeyGenInternal(seedI, pkI, skI, wsI, ops);
            }
            """
        )
    )
    print(f"rewrote: {gm}")

    # ub entry（兼容路径，同样 MULTI_INST）
    ub = d / "aiv_mldsa_keygen_ub.cpp"
    ub_text = ub.read_text()
    # Replace signature and GetBlockIdx gate similarly if present
    if "uint32_t nInst" not in ub_text:
        ub_text = ub_text.replace(
            "extern \"C\" __global__ __aicore__ void aiv_mldsa_keygen_ub(GM_ADDR seed, GM_ADDR pk, GM_ADDR sk,\n"
            "                                                          GM_ADDR workspace)",
            "extern \"C\" __global__ __aicore__ void aiv_mldsa_keygen_ub(GM_ADDR seed, GM_ADDR pk, GM_ADDR sk,\n"
            "                                                          GM_ADDR workspace, uint32_t nInst)",
        )
        ub_text = ub_text.replace(
            "    if (AscendC::GetBlockIdx() != 0) {\n        return;\n    }",
            "    const int32_t bid = static_cast<int32_t>(AscendC::GetBlockIdx());\n"
            "    if (bid < 0 || static_cast<uint32_t>(bid) >= nInst) {\n        return;\n    }\n"
            "    const uint32_t u = static_cast<uint32_t>(bid);\n"
            "    seed = seed + u * mldsa87_device::kSeedBytes;\n"
            "    pk = pk + u * mldsa87_device::kPublicKeyBytes;\n"
            "    sk = sk + u * mldsa87_device::kSecretKeyBytes;\n"
            "    workspace = workspace + u * mldsa87_device::kWorkspaceBytes;",
        )
        if "#include \"params.hpp\"" not in ub_text:
            ub_text = ub_text.replace(
                '#include "dsa_ub_keygen.hpp"',
                '#include "dsa_ub_keygen.hpp"\n#include "params.hpp"',
            )
        ub.write_text(ub_text)
        print(f"patched: {ub}")

    # main.cpp — rewrite with MULTI_INST
    main_path = d / "main.cpp"
    main_path.write_text(
        textwrap.dedent(
            """\
            /**
             * @file main.cpp
             * @brief Host：KeyGen Gather aiv-ntt + MULTI_INST。
             *
             * `MULTI_INST=N`（默认 1）→ blockDim=N；每 AIV 一份完整 KeyGen。
             * `KEYGEN_MEM=gm|ub`（默认 gm）。业务核不因 N 改写。
             * customspec：本目录 *-实现方案-customspec.tex §MULTI_INST。
             */
            #include "data_utils.h"
            #include "params.hpp"

            #include "vendor/aiv_ntt/generated/constants.hpp"
            #include "vendor/aiv_ntt/generated/tables.hpp"
            #include "vendor/aiv_ntt/generated/intt_tables.hpp"

            #include <cstdio>
            #include <cstdlib>
            #include <cstring>

            #ifndef ASCENDC_CPU_DEBUG
            #include "acl/acl.h"
            #include "aclrtlaunch_aiv_mldsa_keygen_ub.h"
            #include "aclrtlaunch_aiv_mldsa_keygen_gm.h"
            #else
            #include "tikicpulib.h"
            #ifndef GM_ADDR
            #define GM_ADDR int8_t *
            #endif
            extern "C" void aiv_mldsa_keygen_ub(GM_ADDR seed, GM_ADDR pk, GM_ADDR sk, GM_ADDR workspace,
                                               uint32_t nInst);
            extern "C" void aiv_mldsa_keygen_gm(GM_ADDR seed, GM_ADDR pk, GM_ADDR sk, GM_ADDR workspace,
                                               uint32_t nInst);
            #endif

            namespace {
            constexpr size_t kSeedBytes = mldsa87_device::kSeedBytes;
            constexpr size_t kPkBytes = mldsa87_device::kPublicKeyBytes;
            constexpr size_t kSkBytes = mldsa87_device::kSecretKeyBytes;
            constexpr size_t kWsBytes = mldsa87_device::kWorkspaceBytes;

            enum class MemPath { Ub, Gm };

            MemPath ParseMemPath()
            {
                const char *e = std::getenv("KEYGEN_MEM");
                if (e != nullptr && (std::strcmp(e, "ub") == 0 || std::strcmp(e, "UB") == 0)) {
                    return MemPath::Ub;
                }
                return MemPath::Gm;
            }

            /** 解析 MULTI_INST∈[1,64]；非法则 FATAL。 */
            uint32_t ParseMultiInst()
            {
                const char *e = std::getenv("MULTI_INST");
                if (e == nullptr || e[0] == '\\0') {
                    return 1u;
                }
                char *end = nullptr;
                unsigned long v = std::strtoul(e, &end, 10);
                if (end == e || *end != '\\0' || v < 1ul || v > 64ul) {
                    std::printf("[FATAL] MULTI_INST invalid: %s (want 1..64)\\n", e);
                    std::exit(2);
                }
                return static_cast<uint32_t>(v);
            }

            void FillAivNttTables(uint8_t *wsBytes)
            {
                auto *ws = reinterpret_cast<int32_t *>(wsBytes);
                std::memcpy(ws + mldsa87_device::kWsAivRoots, single_ntt::kDsaRoots,
                            sizeof(int32_t) * mldsa87_device::kAivRootWords);
                std::memcpy(ws + mldsa87_device::kWsAivMap, single_ntt::kDsaPermutations,
                            sizeof(uint32_t) * mldsa87_device::kAivMapWords);
                std::memcpy(ws + mldsa87_device::kWsAivInttRoots, single_ntt::kInttRoots,
                            sizeof(int32_t) * mldsa87_device::kAivRootWords);
                std::memcpy(ws + mldsa87_device::kWsAivInttScale, single_ntt::kInttScaleF,
                            sizeof(int32_t) * mldsa87_device::kAivInttScaleWords);
                std::memcpy(ws + mldsa87_device::kWsAivInttMap, single_ntt::kInttPermutations,
                            sizeof(uint32_t) * mldsa87_device::kAivMapWords);
            }
            } // namespace

            int32_t main()
            {
                const MemPath path = ParseMemPath();
                const uint32_t nInst = ParseMultiInst();
                const uint32_t blockDim = nInst;
                std::printf("[KEYGEN_MEM] %s (Gather aiv-ntt)\\n", path == MemPath::Ub ? "ub" : "gm");
                std::printf("[MULTI_INST] N=%u blockDim=%u (1 KeyGen instance per AIV)\\n", nInst,
                            blockDim);

            #ifdef ASCENDC_CPU_DEBUG
                AscendC::SetKernelMode(KernelMode::AIV_MODE);
                uint8_t *seedBuf = (uint8_t *)AscendC::GmAlloc(kSeedBytes * nInst);
                uint8_t *pkBuf = (uint8_t *)AscendC::GmAlloc(kPkBytes * nInst);
                uint8_t *skBuf = (uint8_t *)AscendC::GmAlloc(kSkBytes * nInst);
                uint8_t *wsBuf = (uint8_t *)AscendC::GmAlloc(kWsBytes * nInst);
                size_t rs = 0;
                if (!ReadFile("./input/seed.bin", rs, seedBuf, kSeedBytes * nInst) ||
                    rs != kSeedBytes * nInst) {
                    return 1;
                }
                std::memset(wsBuf, 0, kWsBytes * nInst);
                for (uint32_t i = 0; i < nInst; ++i) {
                    FillAivNttTables(wsBuf + i * kWsBytes);
                }
                if (path == MemPath::Ub) {
                    ICPU_RUN_KF(aiv_mldsa_keygen_ub, blockDim, seedBuf, pkBuf, skBuf, wsBuf, nInst);
                } else {
                    ICPU_RUN_KF(aiv_mldsa_keygen_gm, blockDim, seedBuf, pkBuf, skBuf, wsBuf, nInst);
                }
                if (!WriteFile("./output/pk.bin", pkBuf, kPkBytes * nInst)) {
                    return 2;
                }
                if (!WriteFile("./output/sk.bin", skBuf, kSkBytes * nInst)) {
                    return 3;
                }
                AscendC::GmFree((void *)seedBuf);
                AscendC::GmFree((void *)pkBuf);
                AscendC::GmFree((void *)skBuf);
                AscendC::GmFree((void *)wsBuf);
            #else
                CHECK_ACL(aclInit(nullptr));
                int32_t deviceId = 0;
                CHECK_ACL(aclrtSetDevice(deviceId));
                aclrtStream stream = nullptr;
                CHECK_ACL(aclrtCreateStream(&stream));

                uint8_t *seedHost = nullptr, *pkHost = nullptr, *skHost = nullptr, *wsHost = nullptr;
                uint8_t *seedDev = nullptr, *pkDev = nullptr, *skDev = nullptr, *wsDev = nullptr;
                CHECK_ACL(aclrtMallocHost((void **)(&seedHost), kSeedBytes * nInst));
                CHECK_ACL(aclrtMallocHost((void **)(&pkHost), kPkBytes * nInst));
                CHECK_ACL(aclrtMallocHost((void **)(&skHost), kSkBytes * nInst));
                CHECK_ACL(aclrtMallocHost((void **)(&wsHost), kWsBytes * nInst));
                size_t rs = 0;
                if (!ReadFile("./input/seed.bin", rs, seedHost, kSeedBytes * nInst) ||
                    rs != kSeedBytes * nInst) {
                    return 1;
                }
                std::memset(wsHost, 0, kWsBytes * nInst);
                for (uint32_t i = 0; i < nInst; ++i) {
                    FillAivNttTables(wsHost + i * kWsBytes);
                }
                CHECK_ACL(aclrtMalloc((void **)&seedDev, kSeedBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
                CHECK_ACL(aclrtMalloc((void **)&pkDev, kPkBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
                CHECK_ACL(aclrtMalloc((void **)&skDev, kSkBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
                CHECK_ACL(aclrtMalloc((void **)&wsDev, kWsBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
                CHECK_ACL(aclrtMemcpy(seedDev, kSeedBytes * nInst, seedHost, kSeedBytes * nInst,
                                      ACL_MEMCPY_HOST_TO_DEVICE));
                CHECK_ACL(aclrtMemcpy(wsDev, kWsBytes * nInst, wsHost, kWsBytes * nInst,
                                      ACL_MEMCPY_HOST_TO_DEVICE));
                if (path == MemPath::Ub) {
                    ACLRT_LAUNCH_KERNEL(aiv_mldsa_keygen_ub)
                    (blockDim, stream, seedDev, pkDev, skDev, wsDev, nInst);
                } else {
                    ACLRT_LAUNCH_KERNEL(aiv_mldsa_keygen_gm)
                    (blockDim, stream, seedDev, pkDev, skDev, wsDev, nInst);
                }
                CHECK_ACL(aclrtSynchronizeStream(stream));
                CHECK_ACL(aclrtMemcpy(pkHost, kPkBytes * nInst, pkDev, kPkBytes * nInst,
                                      ACL_MEMCPY_DEVICE_TO_HOST));
                CHECK_ACL(aclrtMemcpy(skHost, kSkBytes * nInst, skDev, kSkBytes * nInst,
                                      ACL_MEMCPY_DEVICE_TO_HOST));
                if (!WriteFile("./output/pk.bin", pkHost, kPkBytes * nInst)) {
                    return 2;
                }
                if (!WriteFile("./output/sk.bin", skHost, kSkBytes * nInst)) {
                    return 3;
                }
                CHECK_ACL(aclrtFree(seedDev));
                CHECK_ACL(aclrtFree(pkDev));
                CHECK_ACL(aclrtFree(skDev));
                CHECK_ACL(aclrtFree(wsDev));
                CHECK_ACL(aclrtFreeHost(seedHost));
                CHECK_ACL(aclrtFreeHost(pkHost));
                CHECK_ACL(aclrtFreeHost(skHost));
                CHECK_ACL(aclrtFreeHost(wsHost));
                CHECK_ACL(aclrtDestroyStream(stream));
                CHECK_ACL(aclrtResetDevice(deviceId));
                CHECK_ACL(aclFinalize());
            #endif
                return 0;
            }
            """
        )
    )
    print(f"rewrote: {main_path}")

    # gen_data：按 MULTI_INST 复制同一 ACVP 向量 N 份（门禁用；真多向量可后换）
    gen = d / "scripts/gen_data.py"
    gen.write_text(
        textwrap.dedent(
            """\
            #!/usr/bin/env python3
            \"\"\"ACVP ML-DSA-87 KeyGen → seed/pk/sk；MULTI_INST=N 时复制 N 份拼接。\"\"\"
            from __future__ import annotations

            import json
            import os
            import pathlib
            import sys

            ROOT = pathlib.Path(__file__).resolve().parents[1]
            REPO = ROOT.parents[6]
            ACVP = REPO / "thirdparty/liboqs/tests/ACVP_Vectors/ML-DSA-keyGen-FIPS204/internalProjection.json"


            def main() -> int:
                n = int(os.environ.get("MULTI_INST", "1"))
                if n < 1 or n > 64:
                    print(f"FAIL: MULTI_INST={n}", file=sys.stderr)
                    return 2
                if not ACVP.is_file():
                    print(f"NEED ACVP: {ACVP}", file=sys.stderr)
                    return 2
                data = json.loads(ACVP.read_text())
                seed = pk = sk = None
                for tg in data.get("testGroups", []):
                    if tg.get("parameterSet") != "ML-DSA-87":
                        continue
                    for tc in tg.get("tests", []):
                        seed = bytes.fromhex(tc["seed"])
                        pk = bytes.fromhex(tc["pk"])
                        sk = bytes.fromhex(tc["sk"])
                        break
                    if seed is not None:
                        break
                if seed is None or len(seed) != 32 or len(pk) != 2592 or len(sk) != 4896:
                    print("FAIL: parse ML-DSA-87 ACVP vector", file=sys.stderr)
                    return 1
                inp = ROOT / "input"
                inp.mkdir(parents=True, exist_ok=True)
                (inp / "seed.bin").write_bytes(seed * n)
                (inp / "pk_golden.bin").write_bytes(pk * n)
                (inp / "sk_golden.bin").write_bytes(sk * n)
                print(
                    f"gen_data: ACVP ML-DSA-87 tc0 ×{n} seed={seed.hex()[:16]}… "
                    f"pk={len(pk)}*{n} sk={len(sk)}*{n}"
                )
                return 0


            if __name__ == "__main__":
                raise SystemExit(main())
            """
        )
    )
    print(f"rewrote: {gen}")

    # verify：按实例切片比对
    ver = d / "scripts/verify_result.py"
    ver_old = ver.read_text() if ver.is_file() else ""
    ver.write_text(
        textwrap.dedent(
            """\
            #!/usr/bin/env python3
            \"\"\"逐实例比对 pk/sk 与 ACVP golden（MULTI_INST 切段）。\"\"\"
            from __future__ import annotations

            import os
            import pathlib
            import sys

            ROOT = pathlib.Path(__file__).resolve().parents[1]
            PK = 2592
            SK = 4896


            def main() -> int:
                n = int(os.environ.get("MULTI_INST", "1"))
                out = ROOT / "output"
                gold = ROOT / "input"
                pk = (out / "pk.bin").read_bytes()
                sk = (out / "sk.bin").read_bytes()
                gpk = (gold / "pk_golden.bin").read_bytes()
                gsk = (gold / "sk_golden.bin").read_bytes()
                if len(pk) != PK * n or len(sk) != SK * n:
                    print(f"FAIL: size pk={len(pk)} sk={len(sk)} want {PK*n}/{SK*n}", file=sys.stderr)
                    return 1
                if len(gpk) != PK * n or len(gsk) != SK * n:
                    print(f"FAIL: golden size", file=sys.stderr)
                    return 1
                bad = 0
                for i in range(n):
                    if pk[i * PK : (i + 1) * PK] != gpk[i * PK : (i + 1) * PK]:
                        print(f"FAIL: pk inst{i}", file=sys.stderr)
                        bad += 1
                    if sk[i * SK : (i + 1) * SK] != gsk[i * SK : (i + 1) * SK]:
                        print(f"FAIL: sk inst{i}", file=sys.stderr)
                        bad += 1
                if bad:
                    return 1
                print(f"[PASS] KeyGen pk/sk MULTI_INST={n} max=0")
                return 0


            if __name__ == "__main__":
                raise SystemExit(main())
            """
        )
    )
    print(f"rewrote: {ver} (was {len(ver_old)} bytes)")
    ensure_run_sh_multi_inst(d / "run.sh")


# ---------------------------------------------------------------------------
# Sign
# ---------------------------------------------------------------------------
def patch_sign() -> None:
    d = BASE / "exp-fips204-mldsa-sign-aiv-ntt-87"
    # Read params for sizes
    params = (d / "include/params.hpp").read_text()
    # Keep business; only rewrite entry + patch main carefully

    entry = d / "aiv_mldsa_sign_gm.cpp"
    entry.write_text(
        textwrap.dedent(
            """\
            /**
             * @file aiv_mldsa_sign_gm.cpp
             * @brief ML-DSA-87 Sign_internal GM 核入口（AIV_ONLY · MULTI_INST）。
             *
             * Host blockDim=N / nInst=N；AIV[bid] 跑第 bid 份完整 Sign_internal。
             * 业务核 SignInternal 不因 N 改写。
             */
            #include "dsa_gm_sign.hpp"
            #include "params.hpp"

            #if defined(SIGN_NTT_AIV) && SIGN_NTT_AIV
            #include "aiv_ntt_fwd.hpp"
            #endif

            extern "C" __global__ __aicore__ void aiv_mldsa_sign_gm(GM_ADDR sk, GM_ADDR msg, GM_ADDR rnd,
                                                                    GM_ADDR sig, GM_ADDR workspace,
                                                                    GM_ADDR mlen_buf, uint32_t nInst)
            {
                KERNEL_TASK_TYPE_DEFAULT(KERNEL_TYPE_AIV_ONLY);
                const int32_t bid = static_cast<int32_t>(AscendC::GetBlockIdx());
                if (bid < 0 || static_cast<uint32_t>(bid) >= nInst) {
                    return;
                }
                const uint32_t u = static_cast<uint32_t>(bid);
                GM_ADDR skI = sk + u * mldsa87_sign_device::kSecretKeyBytes;
                GM_ADDR msgI = msg + u * mldsa87_sign_device::kMaxMsgBytes;
                GM_ADDR rndI = rnd + u * mldsa87_sign_device::kRndBytes;
                GM_ADDR sigI = sig + u * mldsa87_sign_device::kSigBytes;
                GM_ADDR wsI = workspace + u * mldsa87_sign_device::kWorkspaceBytes;
                GM_ADDR mlenI = mlen_buf + u * 4u;

                __gm__ uint8_t *mlenBytes = reinterpret_cast<__gm__ uint8_t *>(mlenI);
                const uint32_t mlen = static_cast<uint32_t>(mlenBytes[0]) |
                                      (static_cast<uint32_t>(mlenBytes[1]) << 8) |
                                      (static_cast<uint32_t>(mlenBytes[2]) << 16) |
                                      (static_cast<uint32_t>(mlenBytes[3]) << 24);

                mldsa87_sign_device::SignNttOps ops{};
            #if defined(SIGN_NTT_AIV) && SIGN_NTT_AIV
                __gm__ int32_t *ws = reinterpret_cast<__gm__ int32_t *>(wsI);
                mldsa87_sign_device::MlDsaAivNttFwd fwd;
                fwd.Init(reinterpret_cast<GM_ADDR>(ws + mldsa87_sign_device::kWsAivRoots),
                         reinterpret_cast<GM_ADDR>(ws + mldsa87_sign_device::kWsAivMap),
                         reinterpret_cast<GM_ADDR>(ws + mldsa87_sign_device::kWsAivInttRoots),
                         reinterpret_cast<GM_ADDR>(ws + mldsa87_sign_device::kWsAivInttScale),
                         reinterpret_cast<GM_ADDR>(ws + mldsa87_sign_device::kWsAivInttMap));
                ops.fwd = &fwd;
                ops.scratch = ws + mldsa87_sign_device::kWsScratch;
            #endif
                mldsa87_sign_device::SignInternal(skI, msgI, rndI, sigI, wsI, mlen, ops);
            }
            """
        )
    )
    print(f"rewrote: {entry}")

    # Patch main.cpp: add ParseMultiInst and scale buffers — use regex-ish careful rewrite via reading
    main = d / "main.cpp"
    text = main.read_text()
    # extern declarations
    text = text.replace(
        "extern \"C\" void aiv_mldsa_sign_gm(GM_ADDR sk, GM_ADDR msg, GM_ADDR rnd, GM_ADDR sig,\n"
        "                                  GM_ADDR workspace, GM_ADDR mlen_buf);",
        "extern \"C\" void aiv_mldsa_sign_gm(GM_ADDR sk, GM_ADDR msg, GM_ADDR rnd, GM_ADDR sig,\n"
        "                                  GM_ADDR workspace, GM_ADDR mlen_buf, uint32_t nInst);",
    )
    # Insert ParseMultiInst before main if missing
    if "ParseMultiInst" not in text:
        helper = textwrap.dedent(
            """\
            uint32_t ParseMultiInst()
            {
                const char *e = std::getenv("MULTI_INST");
                if (e == nullptr || e[0] == '\\0') {
                    return 1u;
                }
                char *end = nullptr;
                unsigned long v = std::strtoul(e, &end, 10);
                if (end == e || *end != '\\0' || v < 1ul || v > 64ul) {
                    std::printf("[FATAL] MULTI_INST invalid: %s (want 1..64)\\n", e);
                    std::exit(2);
                }
                return static_cast<uint32_t>(v);
            }

            """
        )
        text = text.replace("} // namespace\n\nint32_t main()", "} // namespace\n\n" + helper + "int32_t main()", 1)
        # Actually ParseMultiInst should be inside namespace or before — put before main outside
        # Fix: I inserted wrong — helper has ParseMultiInst after namespace close which is OK at file scope

    # Replace blockDim = 1 and add nInst
    if "ParseMultiInst()" not in text.split("int32_t main()")[1][:400]:
        text = text.replace(
            "int32_t main()\n{\n    uint32_t blockDim = 1;",
            "int32_t main()\n{\n    const uint32_t nInst = ParseMultiInst();\n"
            "    const uint32_t blockDim = nInst;\n"
            "    std::printf(\"[MULTI_INST] N=%u blockDim=%u (1 Sign instance per AIV)\\n\", nInst, blockDim);",
            1,
        )

    # Scale allocations: kSkBytes -> kSkBytes * nInst etc. — do carefully for both CPU and NPU paths
    # This is error-prone with partial replace; rewrite main fully from probe template with MULTI_INST
    main.write_text(_sign_main_full())
    print(f"rewrote: {main}")

    _patch_sign_scripts(d)
    ensure_run_sh_multi_inst(d / "run.sh")


def _sign_main_full() -> str:
    return textwrap.dedent(
        """\
        /**
         * @file main.cpp
         * @brief Host：Sign_internal Gather aiv-ntt + MULTI_INST。
         * customspec：本目录 *-实现方案-customspec.tex §MULTI_INST。
         */
        #include "data_utils.h"
        #include "params.hpp"

        #if defined(SIGN_NTT_AIV) && SIGN_NTT_AIV
        #include "vendor/aiv_ntt/generated/constants.hpp"
        #include "vendor/aiv_ntt/generated/tables.hpp"
        #include "vendor/aiv_ntt/generated/intt_tables.hpp"
        #endif

        #include <cstdio>
        #include <cstdlib>
        #include <cstring>

        #ifndef ASCENDC_CPU_DEBUG
        #include "acl/acl.h"
        #include "aclrtlaunch_aiv_mldsa_sign_gm.h"
        #else
        #include "tikicpulib.h"
        #ifndef GM_ADDR
        #define GM_ADDR int8_t *
        #endif
        extern "C" void aiv_mldsa_sign_gm(GM_ADDR sk, GM_ADDR msg, GM_ADDR rnd, GM_ADDR sig,
                                          GM_ADDR workspace, GM_ADDR mlen_buf, uint32_t nInst);
        #endif

        namespace {
        constexpr size_t kSkBytes = mldsa87_sign_device::kSecretKeyBytes;
        constexpr size_t kSigBytes = mldsa87_sign_device::kSigBytes;
        constexpr size_t kRndBytes = mldsa87_sign_device::kRndBytes;
        constexpr size_t kWsBytes = mldsa87_sign_device::kWorkspaceBytes;
        constexpr size_t kMaxMsg = mldsa87_sign_device::kMaxMsgBytes;

        uint32_t ParseMultiInst()
        {
            const char *e = std::getenv("MULTI_INST");
            if (e == nullptr || e[0] == '\\0') {
                return 1u;
            }
            char *end = nullptr;
            unsigned long v = std::strtoul(e, &end, 10);
            if (end == e || *end != '\\0' || v < 1ul || v > 64ul) {
                std::printf("[FATAL] MULTI_INST invalid: %s (want 1..64)\\n", e);
                std::exit(2);
            }
            return static_cast<uint32_t>(v);
        }

        void FillAivNttTables(uint8_t *wsBytes)
        {
        #if defined(SIGN_NTT_AIV) && SIGN_NTT_AIV
            auto *ws = reinterpret_cast<int32_t *>(wsBytes);
            std::memcpy(ws + mldsa87_sign_device::kWsAivRoots, single_ntt::kDsaRoots,
                        sizeof(int32_t) * mldsa87_sign_device::kAivRootWords);
            std::memcpy(ws + mldsa87_sign_device::kWsAivMap, single_ntt::kDsaPermutations,
                        sizeof(uint32_t) * mldsa87_sign_device::kAivMapWords);
            std::memcpy(ws + mldsa87_sign_device::kWsAivInttRoots, single_ntt::kInttRoots,
                        sizeof(int32_t) * mldsa87_sign_device::kAivRootWords);
            std::memcpy(ws + mldsa87_sign_device::kWsAivInttScale, single_ntt::kInttScaleF,
                        sizeof(int32_t) * mldsa87_sign_device::kAivInttScaleWords);
            std::memcpy(ws + mldsa87_sign_device::kWsAivInttMap, single_ntt::kInttPermutations,
                        sizeof(uint32_t) * mldsa87_sign_device::kAivMapWords);
        #else
            (void)wsBytes;
        #endif
        }
        } // namespace

        int32_t main()
        {
            const uint32_t nInst = ParseMultiInst();
            const uint32_t blockDim = nInst;
            std::printf("[MULTI_INST] N=%u blockDim=%u (1 Sign instance per AIV)\\n", nInst, blockDim);

        #ifdef ASCENDC_CPU_DEBUG
            AscendC::SetKernelMode(KernelMode::AIV_MODE);
            uint8_t *skBuf = (uint8_t *)AscendC::GmAlloc(kSkBytes * nInst);
            uint8_t *msgBuf = (uint8_t *)AscendC::GmAlloc(kMaxMsg * nInst);
            uint8_t *rndBuf = (uint8_t *)AscendC::GmAlloc(kRndBytes * nInst);
            uint8_t *sigBuf = (uint8_t *)AscendC::GmAlloc(kSigBytes * nInst);
            uint8_t *wsBuf = (uint8_t *)AscendC::GmAlloc(kWsBytes * nInst);
            uint8_t *mlenBuf = (uint8_t *)AscendC::GmAlloc(4 * nInst);

            size_t rs = 0;
            if (!ReadFile("./input/sk.bin", rs, skBuf, kSkBytes * nInst) || rs != kSkBytes * nInst) {
                std::fprintf(stderr, "FAIL: read sk.bin\\n");
                return 1;
            }
            if (!ReadFile("./input/rnd.bin", rs, rndBuf, kRndBytes * nInst) || rs != kRndBytes * nInst) {
                std::fprintf(stderr, "FAIL: read rnd.bin\\n");
                return 1;
            }
            if (!ReadFile("./input/mlen.bin", rs, mlenBuf, 4 * nInst) || rs != 4 * nInst) {
                std::fprintf(stderr, "FAIL: read mlen.bin\\n");
                return 1;
            }
            // 校验每实例 mlen 一致且合法；msg 按每实例 kMaxMsg 槽读取
            const uint32_t mlen0 = static_cast<uint32_t>(mlenBuf[0]) | (static_cast<uint32_t>(mlenBuf[1]) << 8) |
                                   (static_cast<uint32_t>(mlenBuf[2]) << 16) |
                                   (static_cast<uint32_t>(mlenBuf[3]) << 24);
            if (mlen0 == 0 || mlen0 > kMaxMsg) {
                std::fprintf(stderr, "FAIL: mlen=%u out of range\\n", mlen0);
                return 1;
            }
            if (!ReadFile("./input/msg.bin", rs, msgBuf, kMaxMsg * nInst) || rs != kMaxMsg * nInst) {
                // 允许 gen_data 写紧凑 mlen*n；若失败再试 mlen0*n
                if (!ReadFile("./input/msg.bin", rs, msgBuf, mlen0 * nInst) || rs != mlen0 * nInst) {
                    std::fprintf(stderr, "FAIL: read msg.bin\\n");
                    return 1;
                }
                // 紧凑布局 → 展开到每槽 kMaxMsg
                for (uint32_t i = nInst; i-- > 0;) {
                    std::memmove(msgBuf + i * kMaxMsg, msgBuf + i * mlen0, mlen0);
                }
            }

            std::memset(sigBuf, 0, kSigBytes * nInst);
            std::memset(wsBuf, 0, kWsBytes * nInst);
            for (uint32_t i = 0; i < nInst; ++i) {
                FillAivNttTables(wsBuf + i * kWsBytes);
            }
            ICPU_RUN_KF(aiv_mldsa_sign_gm, blockDim, skBuf, msgBuf, rndBuf, sigBuf, wsBuf, mlenBuf, nInst);
            if (!WriteFile("./output/sig.bin", sigBuf, kSigBytes * nInst)) {
                return 2;
            }
            AscendC::GmFree((void *)skBuf);
            AscendC::GmFree((void *)msgBuf);
            AscendC::GmFree((void *)rndBuf);
            AscendC::GmFree((void *)sigBuf);
            AscendC::GmFree((void *)wsBuf);
            AscendC::GmFree((void *)mlenBuf);
        #else
            CHECK_ACL(aclInit(nullptr));
            int32_t deviceId = 0;
            CHECK_ACL(aclrtSetDevice(deviceId));
            aclrtStream stream = nullptr;
            CHECK_ACL(aclrtCreateStream(&stream));

            uint8_t *skH = nullptr, *msgH = nullptr, *rndH = nullptr, *sigH = nullptr, *wsH = nullptr,
                    *mlenH = nullptr;
            uint8_t *skD = nullptr, *msgD = nullptr, *rndD = nullptr, *sigD = nullptr, *wsD = nullptr,
                    *mlenD = nullptr;
            CHECK_ACL(aclrtMallocHost((void **)&skH, kSkBytes * nInst));
            CHECK_ACL(aclrtMallocHost((void **)&msgH, kMaxMsg * nInst));
            CHECK_ACL(aclrtMallocHost((void **)&rndH, kRndBytes * nInst));
            CHECK_ACL(aclrtMallocHost((void **)&sigH, kSigBytes * nInst));
            CHECK_ACL(aclrtMallocHost((void **)&wsH, kWsBytes * nInst));
            CHECK_ACL(aclrtMallocHost((void **)&mlenH, 4 * nInst));
            size_t rs = 0;
            if (!ReadFile("./input/sk.bin", rs, skH, kSkBytes * nInst) || rs != kSkBytes * nInst) {
                return 1;
            }
            if (!ReadFile("./input/rnd.bin", rs, rndH, kRndBytes * nInst) || rs != kRndBytes * nInst) {
                return 1;
            }
            if (!ReadFile("./input/mlen.bin", rs, mlenH, 4 * nInst) || rs != 4 * nInst) {
                return 1;
            }
            const uint32_t mlen0 = static_cast<uint32_t>(mlenH[0]) | (static_cast<uint32_t>(mlenH[1]) << 8) |
                                   (static_cast<uint32_t>(mlenH[2]) << 16) |
                                   (static_cast<uint32_t>(mlenH[3]) << 24);
            std::memset(msgH, 0, kMaxMsg * nInst);
            if (!ReadFile("./input/msg.bin", rs, msgH, kMaxMsg * nInst) || rs != kMaxMsg * nInst) {
                if (!ReadFile("./input/msg.bin", rs, msgH, mlen0 * nInst) || rs != mlen0 * nInst) {
                    return 1;
                }
                for (uint32_t i = nInst; i-- > 0;) {
                    std::memmove(msgH + i * kMaxMsg, msgH + i * mlen0, mlen0);
                }
            }
            std::memset(sigH, 0, kSigBytes * nInst);
            std::memset(wsH, 0, kWsBytes * nInst);
            for (uint32_t i = 0; i < nInst; ++i) {
                FillAivNttTables(wsH + i * kWsBytes);
            }
            CHECK_ACL(aclrtMalloc((void **)&skD, kSkBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
            CHECK_ACL(aclrtMalloc((void **)&msgD, kMaxMsg * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
            CHECK_ACL(aclrtMalloc((void **)&rndD, kRndBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
            CHECK_ACL(aclrtMalloc((void **)&sigD, kSigBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
            CHECK_ACL(aclrtMalloc((void **)&wsD, kWsBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
            CHECK_ACL(aclrtMalloc((void **)&mlenD, 4 * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
            CHECK_ACL(aclrtMemcpy(skD, kSkBytes * nInst, skH, kSkBytes * nInst, ACL_MEMCPY_HOST_TO_DEVICE));
            CHECK_ACL(aclrtMemcpy(msgD, kMaxMsg * nInst, msgH, kMaxMsg * nInst, ACL_MEMCPY_HOST_TO_DEVICE));
            CHECK_ACL(aclrtMemcpy(rndD, kRndBytes * nInst, rndH, kRndBytes * nInst, ACL_MEMCPY_HOST_TO_DEVICE));
            CHECK_ACL(aclrtMemcpy(wsD, kWsBytes * nInst, wsH, kWsBytes * nInst, ACL_MEMCPY_HOST_TO_DEVICE));
            CHECK_ACL(aclrtMemcpy(mlenD, 4 * nInst, mlenH, 4 * nInst, ACL_MEMCPY_HOST_TO_DEVICE));
            ACLRT_LAUNCH_KERNEL(aiv_mldsa_sign_gm)
            (blockDim, stream, skD, msgD, rndD, sigD, wsD, mlenD, nInst);
            CHECK_ACL(aclrtSynchronizeStream(stream));
            CHECK_ACL(aclrtMemcpy(sigH, kSigBytes * nInst, sigD, kSigBytes * nInst, ACL_MEMCPY_DEVICE_TO_HOST));
            if (!WriteFile("./output/sig.bin", sigH, kSigBytes * nInst)) {
                return 2;
            }
            CHECK_ACL(aclrtFree(skD));
            CHECK_ACL(aclrtFree(msgD));
            CHECK_ACL(aclrtFree(rndD));
            CHECK_ACL(aclrtFree(sigD));
            CHECK_ACL(aclrtFree(wsD));
            CHECK_ACL(aclrtFree(mlenD));
            CHECK_ACL(aclrtFreeHost(skH));
            CHECK_ACL(aclrtFreeHost(msgH));
            CHECK_ACL(aclrtFreeHost(rndH));
            CHECK_ACL(aclrtFreeHost(sigH));
            CHECK_ACL(aclrtFreeHost(wsH));
            CHECK_ACL(aclrtFreeHost(mlenH));
            CHECK_ACL(aclrtDestroyStream(stream));
            CHECK_ACL(aclrtResetDevice(deviceId));
            CHECK_ACL(aclFinalize());
        #endif
            return 0;
        }
        """
    )


# Fix _patch_sign_scripts to just copy-adapt probe file
def _patch_sign_scripts(d: pathlib.Path) -> None:  # noqa: F811
    probe_gen = REPO / "ascendc-tests/probe-f204-aiv-ntt-sign-device/scripts/gen_data.py"
    text = probe_gen.read_text()
    text = text.replace("REPO = ROOT.parents[1]", "REPO = ROOT.parents[6]")
    if "import os" not in text:
        text = text.replace("from __future__ import annotations\n", "from __future__ import annotations\nimport os\n", 1)
    if "MULTI_INST" not in text:
        text = text.replace(
            "def main() -> int:",
            "def main() -> int:\n    n = int(os.environ.get(\"MULTI_INST\", \"1\"))\n"
            "    if not (1 <= n <= 64):\n"
            "        print(f\"FAIL: MULTI_INST={n}\", file=sys.stderr)\n"
            "        return 2",
            1,
        )
        text = re.sub(r"\.write_bytes\(([a-zA-Z_][a-zA-Z0-9_]*)\)", r".write_bytes(\1 * n)", text)
        # struct.pack to file: handle mlen specially — often write_bytes(struct.pack(...))
        text = re.sub(
            r"\.write_bytes\((struct\.pack\([^)]+\))\)",
            r".write_bytes((\1) * n)",
            text,
        )
        text = text.replace(" * n * n", " * n")
    (d / "scripts/gen_data.py").write_text(text)
    print("rewrote sign gen_data from probe")

    (d / "scripts/verify_result.py").write_text(
        textwrap.dedent(
            """\
            #!/usr/bin/env python3
            \"\"\"逐实例比对 sig.bin 与 golden。\"\"\"
            from __future__ import annotations

            import os
            import pathlib
            import sys

            ROOT = pathlib.Path(__file__).resolve().parents[1]
            SIG = 4627


            def main() -> int:
                n = int(os.environ.get("MULTI_INST", "1"))
                out = (ROOT / "output" / "sig.bin").read_bytes()
                gold = (ROOT / "input" / "sig_golden.bin").read_bytes()
                if len(out) != SIG * n or len(gold) != SIG * n:
                    print(f"FAIL: size out={len(out)} gold={len(gold)} want {SIG * n}", file=sys.stderr)
                    return 1
                for i in range(n):
                    if out[i * SIG : (i + 1) * SIG] != gold[i * SIG : (i + 1) * SIG]:
                        print(f"FAIL: sig inst{i}", file=sys.stderr)
                        return 1
                print(f"[PASS] Sign sig MULTI_INST={n} max=0")
                return 0


            if __name__ == "__main__":
                raise SystemExit(main())
            """
        )
    )
    print("rewrote sign verify")


# ---------------------------------------------------------------------------
# Verify
# ---------------------------------------------------------------------------
def patch_verify() -> None:
    d = BASE / "exp-fips204-mldsa-verify-aiv-ntt-87"
    (d / "aiv_mldsa_verify_gm.cpp").write_text(
        textwrap.dedent(
            """\
            /**
             * @file aiv_mldsa_verify_gm.cpp
             * @brief ML-DSA-87 Verify_internal GM 核入口（AIV_ONLY · MULTI_INST）。
             *
             * 默认 VERIFY_NTT_AIV=1 · E2 UseHint fuse（VERIFY_EXP=baseline）。
             * 业务核 VerifyInternal 不因 N 改写。
             */
            #include "dsa_gm_verify.hpp"
            #include "params.hpp"

            #if defined(VERIFY_NTT_AIV) && VERIFY_NTT_AIV
            #include "aiv_ntt_fwd.hpp"
            #endif

            extern "C" __global__ __aicore__ void aiv_mldsa_verify_gm(GM_ADDR pk, GM_ADDR sig, GM_ADDR msg,
                                                                      GM_ADDR ok, GM_ADDR workspace,
                                                                      GM_ADDR mlen_buf, uint32_t nInst)
            {
                KERNEL_TASK_TYPE_DEFAULT(KERNEL_TYPE_AIV_ONLY);
                const int32_t bid = static_cast<int32_t>(AscendC::GetBlockIdx());
                if (bid < 0 || static_cast<uint32_t>(bid) >= nInst) {
                    return;
                }
                const uint32_t u = static_cast<uint32_t>(bid);
                GM_ADDR pkI = pk + u * mldsa87_verify_device::kPublicKeyBytes;
                GM_ADDR sigI = sig + u * mldsa87_verify_device::kSigBytes;
                GM_ADDR msgI = msg + u * mldsa87_verify_device::kMaxMsgBytes;
                GM_ADDR okI = ok + u * 4u;  // u32 ok per instance
                GM_ADDR wsI = workspace + u * mldsa87_verify_device::kWorkspaceBytes;
                GM_ADDR mlenI = mlen_buf + u * 4u;

                __gm__ uint8_t *mlenBytes = reinterpret_cast<__gm__ uint8_t *>(mlenI);
                const uint32_t mlen = static_cast<uint32_t>(mlenBytes[0]) |
                                      (static_cast<uint32_t>(mlenBytes[1]) << 8) |
                                      (static_cast<uint32_t>(mlenBytes[2]) << 16) |
                                      (static_cast<uint32_t>(mlenBytes[3]) << 24);

                mldsa87_verify_device::VerifyNttOps ops{};
            #if defined(VERIFY_NTT_AIV) && VERIFY_NTT_AIV
                __gm__ int32_t *ws = reinterpret_cast<__gm__ int32_t *>(wsI);
                mldsa87_verify_device::MlDsaAivNttFwd fwd;
                fwd.Init(reinterpret_cast<GM_ADDR>(ws + mldsa87_verify_device::kWsAivRoots),
                         reinterpret_cast<GM_ADDR>(ws + mldsa87_verify_device::kWsAivMap),
                         reinterpret_cast<GM_ADDR>(ws + mldsa87_verify_device::kWsAivInttRoots),
                         reinterpret_cast<GM_ADDR>(ws + mldsa87_verify_device::kWsAivInttScale),
                         reinterpret_cast<GM_ADDR>(ws + mldsa87_verify_device::kWsAivInttMap));
                ops.fwd = &fwd;
                ops.scratch = ws + mldsa87_verify_device::kWsScratch;
            #endif
                mldsa87_verify_device::VerifyInternal(pkI, sigI, msgI, okI, wsI, mlen, ops);
            }
            """
        )
    )
    print("rewrote verify entry")

    # main from probe with MULTI_INST — read probe and generate
    probe_main = (REPO / "ascendc-tests/probe-f204-aiv-ntt-verify-device/main.cpp").read_text()
    # Easier: write full main similar to sign
    (d / "main.cpp").write_text(_verify_main_full())
    print("rewrote verify main")

    probe_gen = REPO / "ascendc-tests/probe-f204-aiv-ntt-verify-device/scripts/gen_data.py"
    text = probe_gen.read_text()
    text = text.replace("REPO = ROOT.parents[1]", "REPO = ROOT.parents[6]")
    if "import os" not in text:
        text = text.replace("from __future__ import annotations\n", "from __future__ import annotations\nimport os\n", 1)
    if "MULTI_INST" not in text:
        text = text.replace(
            "def main() -> int:",
            "def main() -> int:\n    n = int(os.environ.get(\"MULTI_INST\", \"1\"))\n"
            "    if not (1 <= n <= 64):\n"
            "        print(f\"FAIL: MULTI_INST={n}\", file=sys.stderr)\n"
            "        return 2",
            1,
        )
        text = re.sub(r"\.write_bytes\(([a-zA-Z_][a-zA-Z0-9_]*)\)", r".write_bytes(\1 * n)", text)
        text = re.sub(r"\.write_bytes\((struct\.pack\([^)]+\))\)", r".write_bytes((\1) * n)", text)
        text = text.replace(" * n * n", " * n")
    (d / "scripts/gen_data.py").write_text(text)

    (d / "scripts/verify_result.py").write_text(
        textwrap.dedent(
            """\
            #!/usr/bin/env python3
            \"\"\"逐实例比对 ok 与期望（accept/reject）。\"\"\"
            from __future__ import annotations

            import os
            import pathlib
            import struct
            import sys

            ROOT = pathlib.Path(__file__).resolve().parents[1]


            def main() -> int:
                n = int(os.environ.get("MULTI_INST", "1"))
                out = (ROOT / "output" / "ok.bin").read_bytes()
                # 期望：input/ok_golden.bin 为每实例 4B LE（0=accept）
                gold_path = ROOT / "input" / "ok_golden.bin"
                if gold_path.is_file():
                    gold = gold_path.read_bytes()
                    if len(out) != 4 * n or len(gold) != 4 * n:
                        print(f"FAIL: size out={len(out)} gold={len(gold)}", file=sys.stderr)
                        return 1
                    if out != gold:
                        print("FAIL: ok mismatch", file=sys.stderr)
                        return 1
                else:
                    # 无 golden 时：默认期望全 accept(0)
                    if len(out) != 4 * n:
                        print(f"FAIL: ok size {len(out)}", file=sys.stderr)
                        return 1
                    for i in range(n):
                        v = struct.unpack_from("<I", out, i * 4)[0]
                        if v != 0:
                            print(f"FAIL: inst{i} ok={v} want 0", file=sys.stderr)
                            return 1
                print(f"[PASS] Verify ok MULTI_INST={n}")
                return 0


            if __name__ == "__main__":
                raise SystemExit(main())
            """
        )
    )
    ensure_run_sh_multi_inst(d / "run.sh")


def _verify_main_full() -> str:
    return textwrap.dedent(
        """\
        /**
         * @file main.cpp
         * @brief Host：Verify_internal Gather aiv-ntt + MULTI_INST（E2 baseline）。
         */
        #include "data_utils.h"
        #include "params.hpp"

        #if defined(VERIFY_NTT_AIV) && VERIFY_NTT_AIV
        #include "vendor/aiv_ntt/generated/constants.hpp"
        #include "vendor/aiv_ntt/generated/tables.hpp"
        #include "vendor/aiv_ntt/generated/intt_tables.hpp"
        #endif

        #include <cstdio>
        #include <cstdlib>
        #include <cstring>

        #ifndef ASCENDC_CPU_DEBUG
        #include "acl/acl.h"
        #include "aclrtlaunch_aiv_mldsa_verify_gm.h"
        #else
        #include "tikicpulib.h"
        #ifndef GM_ADDR
        #define GM_ADDR int8_t *
        #endif
        extern "C" void aiv_mldsa_verify_gm(GM_ADDR pk, GM_ADDR sig, GM_ADDR msg, GM_ADDR ok,
                                            GM_ADDR workspace, GM_ADDR mlen_buf, uint32_t nInst);
        #endif

        namespace {
        constexpr size_t kPkBytes = mldsa87_verify_device::kPublicKeyBytes;
        constexpr size_t kSigBytes = mldsa87_verify_device::kSigBytes;
        constexpr size_t kWsBytes = mldsa87_verify_device::kWorkspaceBytes;
        constexpr size_t kMaxMsg = mldsa87_verify_device::kMaxMsgBytes;

        uint32_t ParseMultiInst()
        {
            const char *e = std::getenv("MULTI_INST");
            if (e == nullptr || e[0] == '\\0') {
                return 1u;
            }
            char *end = nullptr;
            unsigned long v = std::strtoul(e, &end, 10);
            if (end == e || *end != '\\0' || v < 1ul || v > 64ul) {
                std::printf("[FATAL] MULTI_INST invalid: %s (want 1..64)\\n", e);
                std::exit(2);
            }
            return static_cast<uint32_t>(v);
        }

        void FillAivNttTables(uint8_t *wsBytes)
        {
        #if defined(VERIFY_NTT_AIV) && VERIFY_NTT_AIV
            auto *ws = reinterpret_cast<int32_t *>(wsBytes);
            std::memcpy(ws + mldsa87_verify_device::kWsAivRoots, single_ntt::kDsaRoots,
                        sizeof(int32_t) * mldsa87_verify_device::kAivRootWords);
            std::memcpy(ws + mldsa87_verify_device::kWsAivMap, single_ntt::kDsaPermutations,
                        sizeof(uint32_t) * mldsa87_verify_device::kAivMapWords);
            std::memcpy(ws + mldsa87_verify_device::kWsAivInttRoots, single_ntt::kInttRoots,
                        sizeof(int32_t) * mldsa87_verify_device::kAivRootWords);
            std::memcpy(ws + mldsa87_verify_device::kWsAivInttScale, single_ntt::kInttScaleF,
                        sizeof(int32_t) * mldsa87_verify_device::kAivInttScaleWords);
            std::memcpy(ws + mldsa87_verify_device::kWsAivInttMap, single_ntt::kInttPermutations,
                        sizeof(uint32_t) * mldsa87_verify_device::kAivMapWords);
        #else
            (void)wsBytes;
        #endif
        }
        } // namespace

        int32_t main()
        {
            const uint32_t nInst = ParseMultiInst();
            const uint32_t blockDim = nInst;
            std::printf("[MULTI_INST] N=%u blockDim=%u (1 Verify instance per AIV)\\n", nInst, blockDim);

        #ifdef ASCENDC_CPU_DEBUG
            AscendC::SetKernelMode(KernelMode::AIV_MODE);
            uint8_t *pkBuf = (uint8_t *)AscendC::GmAlloc(kPkBytes * nInst);
            uint8_t *sigBuf = (uint8_t *)AscendC::GmAlloc(kSigBytes * nInst);
            uint8_t *msgBuf = (uint8_t *)AscendC::GmAlloc(kMaxMsg * nInst);
            uint8_t *okBuf = (uint8_t *)AscendC::GmAlloc(4 * nInst);
            uint8_t *wsBuf = (uint8_t *)AscendC::GmAlloc(kWsBytes * nInst);
            uint8_t *mlenBuf = (uint8_t *)AscendC::GmAlloc(4 * nInst);
            size_t rs = 0;
            if (!ReadFile("./input/pk.bin", rs, pkBuf, kPkBytes * nInst) || rs != kPkBytes * nInst) {
                return 1;
            }
            if (!ReadFile("./input/sig.bin", rs, sigBuf, kSigBytes * nInst) || rs != kSigBytes * nInst) {
                return 1;
            }
            if (!ReadFile("./input/mlen.bin", rs, mlenBuf, 4 * nInst) || rs != 4 * nInst) {
                return 1;
            }
            const uint32_t mlen0 = static_cast<uint32_t>(mlenBuf[0]) | (static_cast<uint32_t>(mlenBuf[1]) << 8) |
                                   (static_cast<uint32_t>(mlenBuf[2]) << 16) |
                                   (static_cast<uint32_t>(mlenBuf[3]) << 24);
            std::memset(msgBuf, 0, kMaxMsg * nInst);
            if (!ReadFile("./input/msg.bin", rs, msgBuf, kMaxMsg * nInst) || rs != kMaxMsg * nInst) {
                if (!ReadFile("./input/msg.bin", rs, msgBuf, mlen0 * nInst) || rs != mlen0 * nInst) {
                    return 1;
                }
                for (uint32_t i = nInst; i-- > 0;) {
                    std::memmove(msgBuf + i * kMaxMsg, msgBuf + i * mlen0, mlen0);
                }
            }
            std::memset(okBuf, 0xff, 4 * nInst);
            std::memset(wsBuf, 0, kWsBytes * nInst);
            for (uint32_t i = 0; i < nInst; ++i) {
                FillAivNttTables(wsBuf + i * kWsBytes);
            }
            ICPU_RUN_KF(aiv_mldsa_verify_gm, blockDim, pkBuf, sigBuf, msgBuf, okBuf, wsBuf, mlenBuf, nInst);
            if (!WriteFile("./output/ok.bin", okBuf, 4 * nInst)) {
                return 2;
            }
            AscendC::GmFree((void *)pkBuf);
            AscendC::GmFree((void *)sigBuf);
            AscendC::GmFree((void *)msgBuf);
            AscendC::GmFree((void *)okBuf);
            AscendC::GmFree((void *)wsBuf);
            AscendC::GmFree((void *)mlenBuf);
        #else
            CHECK_ACL(aclInit(nullptr));
            int32_t deviceId = 0;
            CHECK_ACL(aclrtSetDevice(deviceId));
            aclrtStream stream = nullptr;
            CHECK_ACL(aclrtCreateStream(&stream));
            uint8_t *pkH = nullptr, *sigH = nullptr, *msgH = nullptr, *okH = nullptr, *wsH = nullptr,
                    *mlenH = nullptr;
            uint8_t *pkD = nullptr, *sigD = nullptr, *msgD = nullptr, *okD = nullptr, *wsD = nullptr,
                    *mlenD = nullptr;
            CHECK_ACL(aclrtMallocHost((void **)&pkH, kPkBytes * nInst));
            CHECK_ACL(aclrtMallocHost((void **)&sigH, kSigBytes * nInst));
            CHECK_ACL(aclrtMallocHost((void **)&msgH, kMaxMsg * nInst));
            CHECK_ACL(aclrtMallocHost((void **)&okH, 4 * nInst));
            CHECK_ACL(aclrtMallocHost((void **)&wsH, kWsBytes * nInst));
            CHECK_ACL(aclrtMallocHost((void **)&mlenH, 4 * nInst));
            size_t rs = 0;
            if (!ReadFile("./input/pk.bin", rs, pkH, kPkBytes * nInst) || rs != kPkBytes * nInst) {
                return 1;
            }
            if (!ReadFile("./input/sig.bin", rs, sigH, kSigBytes * nInst) || rs != kSigBytes * nInst) {
                return 1;
            }
            if (!ReadFile("./input/mlen.bin", rs, mlenH, 4 * nInst) || rs != 4 * nInst) {
                return 1;
            }
            const uint32_t mlen0 = static_cast<uint32_t>(mlenH[0]) | (static_cast<uint32_t>(mlenH[1]) << 8) |
                                   (static_cast<uint32_t>(mlenH[2]) << 16) |
                                   (static_cast<uint32_t>(mlenH[3]) << 24);
            std::memset(msgH, 0, kMaxMsg * nInst);
            if (!ReadFile("./input/msg.bin", rs, msgH, kMaxMsg * nInst) || rs != kMaxMsg * nInst) {
                if (!ReadFile("./input/msg.bin", rs, msgH, mlen0 * nInst) || rs != mlen0 * nInst) {
                    return 1;
                }
                for (uint32_t i = nInst; i-- > 0;) {
                    std::memmove(msgH + i * kMaxMsg, msgH + i * mlen0, mlen0);
                }
            }
            std::memset(okH, 0xff, 4 * nInst);
            std::memset(wsH, 0, kWsBytes * nInst);
            for (uint32_t i = 0; i < nInst; ++i) {
                FillAivNttTables(wsH + i * kWsBytes);
            }
            CHECK_ACL(aclrtMalloc((void **)&pkD, kPkBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
            CHECK_ACL(aclrtMalloc((void **)&sigD, kSigBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
            CHECK_ACL(aclrtMalloc((void **)&msgD, kMaxMsg * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
            CHECK_ACL(aclrtMalloc((void **)&okD, 4 * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
            CHECK_ACL(aclrtMalloc((void **)&wsD, kWsBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
            CHECK_ACL(aclrtMalloc((void **)&mlenD, 4 * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
            CHECK_ACL(aclrtMemcpy(pkD, kPkBytes * nInst, pkH, kPkBytes * nInst, ACL_MEMCPY_HOST_TO_DEVICE));
            CHECK_ACL(aclrtMemcpy(sigD, kSigBytes * nInst, sigH, kSigBytes * nInst, ACL_MEMCPY_HOST_TO_DEVICE));
            CHECK_ACL(aclrtMemcpy(msgD, kMaxMsg * nInst, msgH, kMaxMsg * nInst, ACL_MEMCPY_HOST_TO_DEVICE));
            CHECK_ACL(aclrtMemcpy(wsD, kWsBytes * nInst, wsH, kWsBytes * nInst, ACL_MEMCPY_HOST_TO_DEVICE));
            CHECK_ACL(aclrtMemcpy(mlenD, 4 * nInst, mlenH, 4 * nInst, ACL_MEMCPY_HOST_TO_DEVICE));
            ACLRT_LAUNCH_KERNEL(aiv_mldsa_verify_gm)
            (blockDim, stream, pkD, sigD, msgD, okD, wsD, mlenD, nInst);
            CHECK_ACL(aclrtSynchronizeStream(stream));
            CHECK_ACL(aclrtMemcpy(okH, 4 * nInst, okD, 4 * nInst, ACL_MEMCPY_DEVICE_TO_HOST));
            if (!WriteFile("./output/ok.bin", okH, 4 * nInst)) {
                return 2;
            }
            CHECK_ACL(aclrtFree(pkD));
            CHECK_ACL(aclrtFree(sigD));
            CHECK_ACL(aclrtFree(msgD));
            CHECK_ACL(aclrtFree(okD));
            CHECK_ACL(aclrtFree(wsD));
            CHECK_ACL(aclrtFree(mlenD));
            CHECK_ACL(aclrtFreeHost(pkH));
            CHECK_ACL(aclrtFreeHost(sigH));
            CHECK_ACL(aclrtFreeHost(msgH));
            CHECK_ACL(aclrtFreeHost(okH));
            CHECK_ACL(aclrtFreeHost(wsH));
            CHECK_ACL(aclrtFreeHost(mlenH));
            CHECK_ACL(aclrtDestroyStream(stream));
            CHECK_ACL(aclrtResetDevice(deviceId));
            CHECK_ACL(aclFinalize());
        #endif
            return 0;
        }
        """
    )


def main() -> int:
    patch_keygen()
    patch_sign()
    patch_verify()
    print("[OK] MULTI_INST injected for keygen/sign/verify")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
