#!/usr/bin/env python3
"""Disk-budget preflight: refuse new scratch before it is allocated.

Two limits, both configurable (flag > environment > default):
  min free   DC_SCRATCH_MIN_FREE    default 32G   free bytes that must REMAIN on the
                                                  scratch filesystem after the allocation
  budget     DC_STATE_BUDGET        default 160G  allocated bytes allowed under one
                                                  worktree's state/ after the allocation
                                                  ("0" disables this limit)
  margin     DC_SCRATCH_MARGIN      default 1G    added to the estimate (build objects,
                                                  gate reports, logs)
State usage is measured like `du`: allocated blocks of unique inodes, so hard links
to fixture-store objects count once (and only if they lie under state/).
"""
import os
from pathlib import Path
import shutil
import time

import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from storage.proc import run_bounded

DEFAULTS = dict(min_free='32G', budget='160G', margin='1G')
UNITS = dict(K=1 << 10, M=1 << 20, G=1 << 30, T=1 << 40)


class BudgetError(RuntimeError):
    pass


def parse_size(text):
    text = str(text).strip().upper().removesuffix('B').removesuffix('I')
    if text and text[-1] in UNITS:
        return int(float(text[:-1]) * UNITS[text[-1]])
    return int(text)


def setting(name, override=None):
    if override is not None:
        return parse_size(override)
    return parse_size(os.environ.get('DC_'+dict(min_free='SCRATCH_MIN_FREE', budget='STATE_BUDGET',
                                               margin='SCRATCH_MARGIN')[name], DEFAULTS[name]))


def allocated_bytes(root):
    """(allocated bytes, files) of unique inodes under root; symlinks are not followed."""
    seen, total, files = set(), 0, 0
    stack = [str(root)]
    while stack:
        top = stack.pop()
        try:
            it = os.scandir(top)
        except (FileNotFoundError, NotADirectoryError, PermissionError):
            continue
        with it:
            for e in it:
                try:
                    st = e.stat(follow_symlinks=False)
                except FileNotFoundError:
                    continue
                if e.is_dir(follow_symlinks=False):
                    stack.append(e.path)
                elif not e.is_symlink():
                    files += 1
                key = (st.st_dev, st.st_ino)
                if key in seen:
                    continue
                seen.add(key)
                total += st.st_blocks * 512
    return total, files


def _rounded(size):
    return (size + 4095) // 4096 * 4096


def estimate_tree_bytes(paths):
    total = 0
    for p in paths:
        p = Path(p)
        if p.is_file():
            total += _rounded(p.stat().st_size)
        elif p.is_dir():
            for dirpath, dirs, files in os.walk(p):
                dirs[:] = [d for d in dirs if d != '__pycache__']
                for n in files:
                    try:
                        total += _rounded(os.lstat(os.path.join(dirpath, n)).st_size)
                    except FileNotFoundError:
                        pass
    return total


def estimate_commit_bytes(repo, revision, exclude_prefixes=()):
    out = run_bounded(['git', 'ls-tree', '-r', '-l', revision], 300, cwd=repo, check=True).stdout.decode()
    total = 0
    for line in out.splitlines():
        meta, path = line.split('\t', 1)
        size = meta.split()[3]
        if size != '-' and not path.startswith(tuple(exclude_prefixes)):
            total += _rounded(int(size))
    return total


def preflight(work, need_bytes, state_root=None, min_free=None, budget=None, margin=None):
    """Raise BudgetError (allocating nothing) when the allocation would break a limit.

    Returns a receipt dict to store with the run."""
    min_free, budget, margin = setting('min_free', min_free), setting('budget', budget), setting('margin', margin)
    probe = Path(work)
    while not probe.exists():
        probe = probe.parent
    need = int(need_bytes) + margin
    free = shutil.disk_usage(probe).free
    receipt = dict(time_unix=time.time(), filesystem_probe=str(probe), free_bytes=free,
                   estimated_need_bytes=need, min_free_bytes=min_free, state_budget_bytes=budget,
                   state_root=None if state_root is None else str(state_root))
    if free - need < min_free:
        raise BudgetError('disk preflight refused %s: needs ~%d bytes, %d free, %d must remain free '
                          '(DC_SCRATCH_MIN_FREE / --min-free)' % (work, need, free, min_free))
    if state_root is not None and budget:
        t = time.monotonic()
        used, files = allocated_bytes(state_root)
        receipt.update(state_allocated_bytes=used, state_files=files,
                       state_measure_seconds=round(time.monotonic()-t, 2))
        if used + need > budget:
            raise BudgetError('state budget refused %s: %s holds %d bytes, +~%d would exceed %d '
                              '(DC_STATE_BUDGET / --state-budget)'
                              % (work, state_root, used, need, budget))
    receipt['status'] = 'PASS'
    return receipt
