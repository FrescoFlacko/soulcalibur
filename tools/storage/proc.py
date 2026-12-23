#!/usr/bin/env python3
"""Bounded child processes that own their whole process group.

Every child starts in a new session (so a new process group whose id is the
child's pid). On a deadline, or when the caller is done with it, the whole group
gets SIGTERM, then SIGKILL after a short grace period, so grandchildren that
ignore SIGTERM are killed too. Every wait is bounded. A descendant that calls
setsid() itself leaves the group and is out of reach; nothing in tools/storage
starts such processes.
"""
import os
from pathlib import Path
import signal
import subprocess
import time

GRACE = 2.0


def group_members(pgid, proc='/proc'):
    """PIDs whose process group is pgid (zombies included, until reaped)."""
    out = []
    for entry in os.scandir(proc):
        if not entry.name.isdigit():
            continue
        try:
            data = Path(entry.path, 'stat').read_text()
        except OSError:
            continue
        fields = data[data.rindex(')')+2:].split()
        if int(fields[2]) == pgid:  # field 5 overall: pgrp
            out.append(int(entry.name))
    return out


def kill_group(pgid, grace=GRACE, popen=None):
    """SIGTERM the group, SIGKILL whatever remains after grace; reap popen. Bounded."""
    for sig in (signal.SIGTERM, signal.SIGKILL):
        try:
            os.killpg(pgid, sig)
        except ProcessLookupError:
            break
        deadline = time.monotonic() + (grace if sig == signal.SIGTERM else 5.0)
        while time.monotonic() < deadline:
            if popen is not None:
                popen.poll()
            live = [p for p in group_members(pgid) if not _zombie(p)]
            if not live:
                break
            time.sleep(0.05)
        else:
            continue
        break
    if popen is not None:
        try:
            popen.wait(timeout=5.0)
        except subprocess.TimeoutExpired:
            pass


def _zombie(pid):
    try:
        data = Path('/proc', str(pid), 'stat').read_text()
    except OSError:
        return True
    return data[data.rindex(')')+2:].split()[0] == 'Z'


def spawn(argv, **kwargs):
    """Popen in its own session/process group."""
    kwargs.setdefault('stdin', subprocess.DEVNULL)
    return subprocess.Popen(argv, start_new_session=True, **kwargs)


def run_bounded(argv, timeout, input=None, cwd=None, env=None, check=False):
    """subprocess.run equivalent with a finite deadline over the whole process group."""
    p = spawn(argv, cwd=cwd, env=env, stdin=subprocess.PIPE if input is not None else subprocess.DEVNULL,
              stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    try:
        out, err = p.communicate(input, timeout=timeout)
    except subprocess.TimeoutExpired:
        kill_group(p.pid, popen=p)
        raise subprocess.TimeoutExpired(argv, timeout) from None
    except BaseException:
        kill_group(p.pid, popen=p)
        raise
    # A normal exit can still leave background grandchildren in the group.
    if [x for x in group_members(p.pid) if not _zombie(x)]:
        kill_group(p.pid)
    r = subprocess.CompletedProcess(argv, p.returncode, out, err)
    if check:
        r.check_returncode()
    return r
