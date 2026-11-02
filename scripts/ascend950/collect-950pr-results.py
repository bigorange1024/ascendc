#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""扫描 950PR 性能/正确性 runs 目录，汇总 run.json → csv / json / md。"""
from __future__ import annotations

import argparse
import csv
import json
from pathlib import Path


def load_runs(root: Path):
    rows = []
    for run_json in sorted(root.rglob('run.json')):
        try:
            data = json.loads(run_json.read_text(encoding='utf-8'))
        except Exception as exc:  # noqa: BLE001 — 汇总工具容错
            rows.append(dict(path=str(run_json), status='PARSE_ERROR', error=str(exc)))
            continue
        rows.append(dict(
            path=str(run_json.relative_to(root)),
            family=data.get('family'),
            operation=data.get('operation'),
            parameter=data.get('parameter'),
            batch=data.get('batch'),
            warmups=data.get('warmups'),
            iterations=data.get('iterations'),
            status=data.get('status'),
            returncode=data.get('returncode'),
            mean_host_api_us=data.get('mean_host_api_us'),
            ops_s=data.get('ops_s'),
            samples=len(data.get('samples_us') or []),
        ))
    return rows


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--root', type=Path, required=True)
    p.add_argument('--label', default='')
    p.add_argument('--out-csv', type=Path)
    p.add_argument('--out-json', type=Path)
    p.add_argument('--out-md', type=Path)
    a = p.parse_args()
    rows = load_runs(a.root)
    payload = dict(label=a.label, root=str(a.root), cases=rows)

    if a.out_json:
        a.out_json.write_text(json.dumps(payload, indent=2, ensure_ascii=False) + '\n', encoding='utf-8')
        print('Wrote', a.out_json)

    fields = ['family', 'operation', 'parameter', 'batch', 'status', 'mean_host_api_us', 'ops_s',
              'samples', 'warmups', 'iterations', 'returncode', 'path']
    if a.out_csv:
        with a.out_csv.open('w', encoding='utf-8', newline='') as fh:
            w = csv.DictWriter(fh, fieldnames=fields, extrasaction='ignore')
            w.writeheader()
            for row in rows:
                w.writerow(row)
        print('Wrote', a.out_csv)

    if a.out_md:
        lines = [f'# 950PR results — {a.label or a.root.name}', '',
                 f'root: `{a.root}`', '',
                 '| family | op | param | batch | status | mean_us | ops/s |',
                 '|---|---|---:|---:|---|---:|---:|']
        for row in rows:
            mean = row.get('mean_host_api_us')
            ops = row.get('ops_s')
            mean_s = f'{mean:.3f}' if isinstance(mean, (int, float)) else ''
            ops_s = f'{ops:.1f}' if isinstance(ops, (int, float)) else ''
            lines.append(
                f"| {row.get('family','')} | {row.get('operation','')} | {row.get('parameter','')} | "
                f"{row.get('batch','')} | {row.get('status','')} | {mean_s} | {ops_s} |")
        a.out_md.write_text('\n'.join(lines) + '\n', encoding='utf-8')
        print('Wrote', a.out_md)

    passed = sum(1 for r in rows if r.get('status') == 'PASS')
    failed = sum(1 for r in rows if r.get('status') not in ('PASS', 'PREPARED'))
    print(json.dumps(dict(total=len(rows), pass_=passed, failed=failed), indent=2))
    return 0 if failed == 0 else 1


if __name__ == '__main__':
    raise SystemExit(main())
