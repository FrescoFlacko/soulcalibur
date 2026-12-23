"""Coordinator-owned, exact-byte exceptions to the integration input policy.

An approval permits fresh measurement, never reuse of a witness for old inputs.
Validators load this file from their own tree, not the worker being inspected.
"""
import json
from pathlib import Path
import re

from matching.core import digest

ROOT = Path(__file__).resolve().parents[2]
LEDGER = ROOT/'docs/matching/approved-inputs.json'
RECIPE_INPUTS = ('build.sh', '.githooks/pre-commit', 'tools/buildcache.py')


def load(path=LEDGER):
    path = Path(path)
    if not path.exists():
        return dict(schema=1, changes=[])
    data = json.loads(path.read_text())
    if data.get('schema') != 1 or not isinstance(data.get('changes'), list):
        raise ValueError('invalid approved-inputs ledger')
    for row in data['changes']:
        rel = Path(row['path'])
        if rel.is_absolute() or '..' in rel.parts:
            raise ValueError('unsafe approved input path')
        if ('before_sha256' not in row
                or not re.fullmatch('[0-9a-f]{64}', row.get('after_sha256', ''))
                or (row.get('before_sha256') is not None
                    and not re.fullmatch('[0-9a-f]{64}', row['before_sha256']))
                or not re.fullmatch('[0-9a-f]{40}', row.get('commit', ''))
                or not row.get('evidence')):
            raise ValueError('incomplete approved input evidence: '+row['path'])
    return data


def allows(ledger, path, before, after):
    old = None if before is None else digest(before)
    new = None if after is None else digest(after)
    return allows_hashes(ledger, path, old, new)


def allows_hashes(ledger, path, before, after):
    return any(row['path'] == str(path) and row['before_sha256'] == before
               and row['after_sha256'] == after for row in ledger['changes'])
