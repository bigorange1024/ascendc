# -*- coding: utf-8 -*-
"""
批处理探针编排层（ML-KEM / ML-DSA 共用逻辑）。

职责：
  - list / check：离线校验 params、runtime.json、runtime.tar.gz、设备 CMake
  - test：按 params.json 组装参数，调用 execute.main 解包并跑 Host
  - build：仅重编设备侧 AscendC 组件（Host ELF 仍来自 runtime.tar.gz）

ROOT 固定为探针根（本文件的 parents[1]），因此 KEM/DSA 两个探针各自拷贝一份 _common。
"""
import argparse
import json
import os
from pathlib import Path
import subprocess
import sys
import tarfile
import tempfile

ROOT = Path(__file__).resolve().parents[1]
# 完整上游包含两族；自包含探针只放一族目录时自动裁剪。
_ALL_FAMILIES = {'ML-KEM': ('kem', ('keygen', 'encaps', 'decaps')),
                 'ML-DSA': ('dsa', ('keygen', 'sign', 'verify'))}
FAMILIES = {name: meta for name, meta in _ALL_FAMILIES.items() if (ROOT / name).is_dir()}


def default_cann():
    """探测 AscendC CMake 包路径；950 轨应优先已 source 的 Ascend91 / ASCEND_HOME_PATH。"""
    for candidate in (
        os.environ.get('ASCEND_HOME_PATH'),
        os.environ.get('CANN_HOME'),
        os.environ.get('ASCEND_TOOLKIT_HOME'),
        str(Path.home() / 'Ascend91' / 'cann'),
        str(Path.home() / 'Ascend91' / 'cann-9.1.0'),
        str(Path.home() / 'Ascend' / 'cann'),
        str(Path.home() / 'Ascend' / 'cann-9.0.0'),
        '/usr/local/Ascend/cann-9.1.0',
        '/usr/local/Ascend/cann',
        '/usr/local/Ascend/ascend-toolkit/latest',
    ):
        if not candidate:
            continue
        path = Path(candidate)
        if (path / 'tools/tikcpp/ascendc_kernel_cmake/ascendc.cmake').is_file():
            return path
    return Path('/usr/local/Ascend/cann-9.1.0')


def build_soc_and_mode():
    """
    设备重编默认 SOC/模式。
    上游/真机：Ascend950PR_* + npu。
    本机缺口探测可覆盖：PQC_SOC_VERSION=Ascend910B4 PQC_RUN_MODE=sim（禁止标绿）。
    """
    return (
        os.environ.get('PQC_SOC_VERSION', 'Ascend950PR_9589'),
        os.environ.get('PQC_RUN_MODE', 'npu'),
    )


def read(path):
    return json.loads(path.read_text(encoding='utf-8'))


def family_name(text):
    aliases = {'kem': 'ML-KEM', 'mlkem': 'ML-KEM', 'ml-kem': 'ML-KEM',
               'dsa': 'ML-DSA', 'mldsa': 'ML-DSA', 'ml-dsa': 'ML-DSA'}
    try:
        return aliases[text.lower()]
    except KeyError:
        raise argparse.ArgumentTypeError('Choose ML-KEM or ML-DSA')


def flow_dir(family, operation):
    """算法名 + 流程名 → 流程目录（含 params.json / build.json / test.py）。"""
    operation = operation.lower()
    if operation not in FAMILIES[family][1]:
        raise ValueError(f'{family} has no {operation} flow')
    return ROOT / family / operation


def test_main(folder, argv=None):
    """
    跑某一流程的完整 Host API 测试（或 --prepare-only）。

    数据流：
      params.json → 参数组与默认 batch
      → 对每个 parameter 调 execute（runtime.json + runtime.tar.gz）
      → 输出目录下 summary.json + <param>/run.json
    """
    cfg = read(folder / 'params.json')
    options = {int(k): v for k, v in cfg['parameters'].items()}
    p = argparse.ArgumentParser(description=f"{cfg['algorithm']} {cfg['operation']} complete API test")
    p.add_argument('--parameter', type=int, choices=sorted(options), help='Omit to test all three parameters')
    p.add_argument('--batch', type=int, help='Batch size; defaults to params.json')
    p.add_argument('--warmups', type=int, default=cfg['defaults']['warmups'])
    p.add_argument('--iterations', type=int, default=cfg['defaults']['iterations'])
    p.add_argument('--output-dir', type=Path, help='New directory; each parameter gets its own subdirectory')
    p.add_argument('--env', action='append', default=[], metavar='PQC_NAME=VALUE')
    p.add_argument('--loader', action='store_true')
    p.add_argument('--list', action='store_true', help='Show parameters and default batch without running')
    p.add_argument('--prepare-only', action='store_true', help='Prepare the program and libraries without executing the NPU')
    a = p.parse_args(argv)
    if a.list:
        print(json.dumps(cfg, indent=2, ensure_ascii=False))
        return 0
    if a.batch is not None and not 1 <= a.batch <= 65536:
        p.error('batch must be in 1..65536')
    if not 0 <= a.warmups <= 1000 or not 1 <= a.iterations <= 10000:
        p.error('warmups must be in 0..1000; iterations in 1..10000')
    for value in a.env:
        if '=' not in value or not value.split('=', 1)[0].startswith('PQC_'):
            p.error('--env must be PQC_NAME=VALUE')
    if a.output_dir:
        output = a.output_dir.resolve()
    else:
        # 默认递增 runs/<算法>/<流程>/run-NNN，避免覆盖历史结果
        base = ROOT / 'runs' / cfg['algorithm'] / folder.name
        number = 1
        while (base / f'run-{number:03d}').exists():
            number += 1
        output = base / f'run-{number:03d}'
    if output.exists():
        p.error('output-dir already exists; select a new directory')
    output.mkdir(parents=True)
    common = folder.parent / 'common'
    family = FAMILIES[cfg['algorithm']][0]
    from execute import main as execute_main
    statuses = []
    for parameter in ([a.parameter] if a.parameter else sorted(options)):
        args = ['--config', str(common / 'runtime.json'), '--runtime', str(common / 'runtime.tar.gz'),
                '--family', family, '--operation', cfg['operation'], '--parameter', str(parameter),
                '--batch', str(a.batch if a.batch is not None else options[parameter]['batch']),
                '--warmups', str(a.warmups), '--iterations', str(a.iterations),
                '--output-dir', str(output / str(parameter))]
        # DSA Sign/Verify：消息/上下文长度写入 Host env（计时外输入准备）
        for field, key in [('message_bytes', 'PQC_MLDSA_MESSAGE_BYTES'),
                           ('context_bytes', 'PQC_MLDSA_CONTEXT_BYTES')]:
            if field in cfg.get('measurement_input', {}):
                args += ['--env', key + '=' + str(cfg['measurement_input'][field])]
        for value in a.env:
            args += ['--env', value]
        if a.loader:
            args.append('--loader')
        if a.prepare_only:
            args.append('--prepare-only')
        status = execute_main(args)
        statuses.append({'parameter': parameter, 'exit_code': status})
        if status:
            break
    (output / 'summary.json').write_text(
        json.dumps(dict(algorithm=cfg['algorithm'], operation=cfg['operation'],
                        mode='prepare-only' if a.prepare_only else 'NPU', cases=statuses),
                   indent=2) + '\n', encoding='utf-8')
    print('Output:', output)
    return int(any(r['exit_code'] for r in statuses))


def build_main(folder, argv=None):
    """
    按 build.json 重编选定设备组件。
    注意：不替换 runtime.tar.gz 内 Host；要把新 .so 用于 test，需手动拷进 prepare 目录
    或依赖 LD_PRELOAD 同名库（KEM execute 已 preload tune/encnoise）。
    """
    config = read(folder / 'build.json')
    p = argparse.ArgumentParser(description='Build the selected device components; leave measured runtime intact')
    p.add_argument('--list', action='store_true')
    p.add_argument('--component', choices=sorted(config['components']), help='Omit to build all components for this flow')
    p.add_argument('--cann', type=Path, default=default_cann())
    p.add_argument('--output-dir', type=Path)
    p.add_argument('--jobs', type=int, default=2)
    p.add_argument('--soc-version', default=None, help='Override SOC (default env PQC_SOC_VERSION or Ascend950PR_9589)')
    p.add_argument('--run-mode', default=None, choices=['npu', 'sim', 'cpu'],
                   help='Override RUN_MODE (default env PQC_RUN_MODE or npu)')
    a = p.parse_args(argv)
    if a.list:
        print(json.dumps(config, indent=2, ensure_ascii=False))
        return 0
    if a.output_dir is None:
        p.error('--output-dir is required')
    if a.jobs < 1:
        p.error('--jobs must be positive')
    if not (a.cann / 'tools/tikcpp/ascendc_kernel_cmake/ascendc.cmake').is_file():
        p.error('CANN AscendC CMake files were not found under --cann')
    soc, mode = build_soc_and_mode()
    if a.soc_version:
        soc = a.soc_version
    if a.run_mode:
        mode = a.run_mode
    out = a.output_dir.resolve()
    if out.exists():
        p.error('output-dir must be new')
    out.mkdir(parents=True)
    print(f'Building with SOC_VERSION={soc} RUN_MODE={mode} CANN={a.cann}')
    for name in ([a.component] if a.component else config['components']):
        spec = config['components'][name]
        dest = out / name
        commands = [
            ['cmake', '-S', str(ROOT / spec['project']), '-B', str(dest), f'-DSOC_VERSION={soc}',
             f'-DRUN_MODE={mode}', '-DCMAKE_BUILD_TYPE=Release', '-DASCEND_CANN_PACKAGE_PATH=' + str(a.cann)],
            ['cmake', '--build', str(dest), '--target', spec['target'], '-j' + str(a.jobs)]]
        for command in commands:
            result = subprocess.run(command)
            if result.returncode:
                return result.returncode
    return 0


def check(prepare_all=False):
    """
    离线完整性：每个 parameter 在 runtime.json 有 case，binary/libraries 在 tar 内，
    且 build.json 指向的工程含 CMakeLists.txt。
    --prepare-all 会实际解包全部 case（仍不碰 NPU）。
    """
    if not FAMILIES:
        raise AssertionError(f'No ML-KEM/ML-DSA tree under {ROOT}')
    count = 0
    expected = sum(len(operations) * 3 for _, operations in FAMILIES.values())
    for family, (_, operations) in FAMILIES.items():
        config = read(ROOT / family / 'common/runtime.json')
        with tarfile.open(ROOT / family / 'common/runtime.tar.gz') as archive:
            members = {m.name for m in archive if m.isfile()}
        for operation in operations:
            folder = ROOT / family / operation
            params = read(folder / 'params.json')
            cases = [c for c in config['cases'] if c['operation'] == params['operation']]
            assert len(cases) == len(params['parameters']) == 3
            for case in cases:
                assert str(case['parameter']) in params['parameters']
                assert case['binary'] in members
                for group in case['libraries']:
                    assert any(name.startswith(group + '/') for name in members)
            for spec in read(folder / 'build.json')['components'].values():
                assert (ROOT / spec['project'] / 'CMakeLists.txt').is_file()
            count += len(cases)
    assert count == expected
    if prepare_all:
        with tempfile.TemporaryDirectory(prefix='pqc-check-') as temporary:
            for family, (_, operations) in FAMILIES.items():
                for operation in operations:
                    output = Path(temporary) / family / operation
                    result = subprocess.run(
                        [sys.executable, '-B', str(ROOT / family / operation / 'test.py'),
                         '--prepare-only', '--output-dir', str(output)],
                        cwd=temporary, capture_output=True, text=True)
                    assert result.returncode == 0, result.stdout + result.stderr
                    for parameter in read(ROOT / family / operation / 'params.json')['parameters']:
                        report = read(output / parameter / 'run.json')
                        assert report['status'] == 'PREPARED' and 'samples_us' not in report
                        assert Path(report['command'][0]).read_bytes()[:4] == b'\x7fELF'
                        assert all(p.read_bytes()[:4] == b'\x7fELF'
                                   for p in (output / parameter / 'lib').glob('*.so'))
    print(f'{count} parameter sets available; ' + ('programs prepared' if prepare_all else 'paths checked'))
    return 0


def main(argv=None):
    p = argparse.ArgumentParser(description='ML-KEM / ML-DSA batch operator package (self-contained probe)')
    sub = p.add_subparsers(dest='command', required=True)
    sub.add_parser('list', help='Show flows and their parameter sets present in this probe')
    v = sub.add_parser('check', help='Check parameter files, libraries and build paths')
    v.add_argument('--prepare-all', action='store_true',
                   help='Prepare all local cases without NPU execution')
    for name in ['test', 'build']:
        a = sub.add_parser(name, add_help=False, help=f'{name} one algorithm flow')
        a.add_argument('algorithm', type=family_name)
        a.add_argument('flow', help='KEM: keygen/encaps/decaps; DSA: keygen/sign/verify')
    args, extra = p.parse_known_args(argv)
    if args.command in ['list', 'check'] and extra:
        p.error('unrecognized arguments: ' + ' '.join(extra))
    if args.command == 'list':
        for family, (_, operations) in FAMILIES.items():
            for operation in operations:
                cfg = read(ROOT / family / operation / 'params.json')
                print(f"{family:6s}  {cfg['operation']:7s}  " + ', '.join(
                    f"{k} (B={v['batch']})" for k, v in sorted(cfg['parameters'].items(), key=lambda item: int(item[0]))))
        return 0
    if args.command == 'check':
        return check(args.prepare_all)
    try:
        folder = flow_dir(args.algorithm, args.flow)
    except ValueError as error:
        p.error(str(error))
    return test_main(folder, extra) if args.command == 'test' else build_main(folder, extra)
