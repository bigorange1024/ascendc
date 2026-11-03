# -*- coding: utf-8 -*-
"""
单 case 执行器：解 runtime.tar.gz → 配环境 → 跑 Host 吞吐 ELF → 解析计时。

正确性口径：
  Host ELF 内部已与 portable 参考交叉（Sign 字节全等、Verify 正负例）。
  本层只检查：进程 returncode==0，且解析到的计时样本数 == iterations。

性能口径（与技术说明 §12 / Ascend-PQC README 一致）：
  - 读取 stdout `sample,…,host_us,device_us` 的 **host_us**（或 DSA KeyGen stderr）
  - mean_host_api_us = 样本均值；ops_s = batch * 1e6 / mean_host_api_us
  - Host API 含打包/H2D/计算/同步/输出/擦除；输入准备与 golden 在计时外
  - device_us 仅旁路，不作为 PERF/COMPARE KPI

产出：output-dir/run.json + stdout.log + stderr.log
"""
import argparse
import json
import os
from pathlib import Path
import re
import statistics
import subprocess
import tarfile


def main(argv=None):
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--config', type=Path, required=True)   # …/common/runtime.json
    p.add_argument('--runtime', type=Path, required=True)  # …/common/runtime.tar.gz
    p.add_argument('--family', choices=['kem', 'dsa'], required=True)
    p.add_argument('--operation', choices=['KeyGen', 'Encaps', 'Decaps', 'Sign', 'Verify'], required=True)
    p.add_argument('--parameter', type=int, required=True)
    p.add_argument('--batch', type=int, required=True)
    p.add_argument('--warmups', type=int, default=5)
    p.add_argument('--iterations', type=int, default=30)
    p.add_argument('--output-dir', type=Path, required=True)
    p.add_argument('--env', action='append', default=[])
    p.add_argument('--loader', action='store_true')
    p.add_argument('--prepare-only', action='store_true')
    a = p.parse_args(argv)

    config = json.loads(a.config.read_text(encoding='utf-8'))
    case = next((c for c in config['cases']
                 if c['operation'] == a.operation and c['parameter'] == a.parameter), None)
    if case is None:
        p.error('The parameter is not available for this operation')

    out = a.output_dir.resolve()
    out.mkdir(parents=True, exist_ok=False)
    libs = out / 'lib'
    libs.mkdir()

    # —— 从 tar 抽出本 case 所需 Host ELF 与全部依赖 .so ——
    with tarfile.open(a.runtime) as archive:
        members = {m.name: m for m in archive if m.isfile()}

        def copy(name, destination, executable=False):
            with archive.extractfile(members[name]) as source:
                destination.write_bytes(source.read())
            if executable:
                destination.chmod(0o755)

        for group in case['libraries']:
            prefix = group + '/'
            for name in members:
                if name.startswith(prefix):
                    copy(name, libs / Path(name).name)
        exe = out / Path(case['binary']).name
        copy(case['binary'], exe, True)

    # HiDevLab Ubuntu 22.04（glibc 2.35）：预编译 Host 若需 GLIBC_2.38（__isoc23_strtol），
    # 就地重绑到 strtol@GLIBC_2.2.5。已兼容则 no-op。可用 PQC_SKIP_GLIBC235_REBIND=1 跳过。
    if os.environ.get('PQC_SKIP_GLIBC235_REBIND', '0') != '1':
        try:
            repo = Path(__file__).resolve().parents[3]
            rebind = repo / 'scripts' / 'ascend950' / 'host_glibc235_rebind.py'
            if rebind.is_file():
                import importlib.util
                spec = importlib.util.spec_from_file_location('host_glibc235_rebind', rebind)
                mod = importlib.util.module_from_spec(spec)
                assert spec.loader is not None
                spec.loader.exec_module(mod)
                if mod.needs_rebind(exe):
                    mod.rebind_elf(exe)
        except Exception as exc:  # noqa: BLE001 — 不阻断；真机仍会以 loader 报错呈现
            print(f'[warn] glibc235 rebind skipped: {exc}', file=__import__('sys').stderr)

    # 清掉继承的 PQC_* / LD_PRELOAD，再注入 case 默认开关 + bench 尺寸
    env = {k: v for k, v in os.environ.items() if not k.startswith('PQC_')}
    env.pop('LD_PRELOAD', None)
    env.update(case['environment'])
    env.update(
        PQC_BENCH_BATCH=str(a.batch),
        PQC_BENCH_WARMUPS=str(a.warmups),
        PQC_BENCH_ITERATIONS=str(a.iterations),
    )
    for setting in a.env:
        key, value = setting.split('=', 1)
        env[key] = value
    env['LD_LIBRARY_PATH'] = str(libs) + ':' + os.environ.get('LD_LIBRARY_PATH', '')

    # KEM：强制优先加载可本地重编的 tune / encnoise（与 build-950 产物同名）
    if a.family == 'kem':
        preload = [libs / 'libpqc_mlkem_tune_npu.so', libs / 'libpqc_mlkem_encnoise_npu.so']
        env['LD_PRELOAD'] = ':'.join(str(path) for path in preload if path.is_file())
    if a.loader:
        env['LD_DEBUG'] = 'libs'

    record = dict(
        family=a.family, operation=a.operation, parameter=a.parameter, batch=a.batch,
        warmups=a.warmups, iterations=a.iterations, command=[str(exe)],
        environment={k: v for k, v in env.items() if k.startswith(('PQC_', 'LD_'))},
    )

    def save():
        (out / 'run.json').write_text(json.dumps(record, indent=2) + '\n', encoding='utf-8')

    if a.prepare_only:
        record['status'] = 'PREPARED'
        save()
        print(json.dumps(dict(operation=a.operation, parameter=a.parameter, status='PREPARED'), indent=2))
        return 0

    result = subprocess.run([str(exe)], env=env, text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    (out / 'stdout.log').write_text(result.stdout, encoding='utf-8')
    (out / 'stderr.log').write_text(result.stderr, encoding='utf-8')

    # DSA KeyGen 批基准把每轮耗时打在 stderr；其余流程用 CSV sample 行第 7 列（Host us）
    if a.family == 'dsa' and a.operation == 'KeyGen':
        times = [float(t) * 1000 for t in re.findall(
            r'iteration_done ML-DSA-\d+ phase=measure iteration=\d+ elapsed_ms=([0-9.]+)', result.stderr)]
    else:
        # sample,parameter,op,batch,aivs,sample_idx,host_us,device_us
        operation = {'KeyGen': '0', 'Encaps': '1', 'Decaps': '2', 'Sign': '0', 'Verify': '1'}[a.operation]
        times = [float(row.split(',')[6]) for row in result.stdout.splitlines()
                 if row.startswith('sample,') and row.split(',')[2] == operation
                 and int(row.split(',')[5]) >= 0]

    passed = result.returncode == 0 and len(times) == a.iterations
    record.update(status='PASS' if passed else 'FAILED', returncode=result.returncode, samples_us=times)
    if times:
        record.update(mean_host_api_us=statistics.mean(times), ops_s=a.batch * 1e6 / statistics.mean(times))
    save()
    print(json.dumps({key: value for key, value in record.items()
                      if key in ('family', 'operation', 'parameter', 'batch', 'status',
                                 'mean_host_api_us', 'ops_s')}, indent=2))
    if not passed:
        print(result.stderr[-2000:])
    return 0 if passed else 1
