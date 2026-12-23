#!/usr/bin/env python3
"""Process/lease/lock liveness for scratch directories.

A PID alone is not identity: PIDs are reused. A lease records (pid, start time in
clock ticks since boot from /proc/<pid>/stat field 22, boot id); it is alive only
while a process with that PID AND that start time exists on the same boot. A
directory is also held while any process has its cwd, root, executable, an open
fd or a mapped file under it, or while any of its lock files is listed in
/proc/locks.
"""
import fcntl
import json
import os
from pathlib import Path
import socket
import time

PROC = Path('/proc')
LEASE_NAME = '.run-lease.json'
LOCK_NAME = '.run.lock'


def boot_id(proc=PROC):
    try:
        return (Path(proc)/'sys/kernel/random/boot_id').read_text().strip()
    except OSError:
        return None


def start_time(pid, proc=PROC):
    """Start time (clock ticks after boot) of pid, or None when it does not exist."""
    try:
        data = (Path(proc)/str(pid)/'stat').read_text()
    except (OSError, ValueError):
        return None
    # comm may contain spaces/parens: fields resume after the LAST ')'.
    rest = data[data.rindex(')')+2:].split()
    return int(rest[19])  # field 22 overall; rest[0] is field 3


def lease_record(pid=None, proc=PROC):
    pid = os.getpid() if pid is None else pid
    return dict(pid=pid, start_time=start_time(pid, proc), boot_id=boot_id(proc),
                host=socket.gethostname(), created_unix=time.time())


def lease_alive(lease, proc=PROC):
    """True only when the exact process (pid + start time, same boot) still exists."""
    try:
        pid, start = int(lease['pid']), lease['start_time']
    except (KeyError, TypeError, ValueError):
        return False
    if lease.get('boot_id') and boot_id(proc) and lease['boot_id'] != boot_id(proc):
        return False
    if lease.get('host') and lease['host'] != socket.gethostname():
        return True  # cannot check another host: treat as held
    current = start_time(pid, proc)
    return current is not None and start is not None and current == start


def locked_inodes(proc=PROC):
    """{(major, minor, inode): [pid, ...]} from /proc/locks (POSIX, FLOCK, OFD)."""
    out = {}
    try:
        lines = (Path(proc)/'locks').read_text().splitlines()
    except OSError:
        return out
    for line in lines:
        parts = line.split()
        if '->' in parts:
            continue  # a blocked waiter; its holder has its own line
        try:
            idx = next(i for i, p in enumerate(parts) if p.count(':') == 2)
            major, minor, ino = parts[idx].split(':')
            out.setdefault((int(major, 16), int(minor, 16), int(ino)), []).append(int(parts[idx-1]))
        except (StopIteration, ValueError, IndexError):
            continue
    return out


def file_lock_key(path):
    st = os.stat(path, follow_symlinks=False)
    return (os.major(st.st_dev), os.minor(st.st_dev), st.st_ino)


def _under(target, roots):
    if not target or not target.startswith('/'):
        return None
    target = target.removesuffix(' (deleted)')
    for root in roots:
        if target == root or target.startswith(root.rstrip('/')+'/'):
            return root
    return None


def process_references(roots, proc=PROC, include_self=False, with_maps=True):
    """[(pid, start_time, cmd, via, path)] for every cwd/root/exe/fd/map under roots,
    plus the list of pids whose /proc entries could not be read."""
    roots = [str(Path(r).resolve()) for r in roots]
    refs, unreadable = [], []
    me = os.getpid()
    for entry in os.scandir(proc):
        if not entry.name.isdigit() or (int(entry.name) == me and not include_self):
            continue
        base = Path(proc)/entry.name
        hits = []
        try:
            for link in ('cwd', 'root', 'exe'):
                try:
                    target = os.readlink(base/link)
                except FileNotFoundError:
                    continue
                if _under(target, roots):
                    hits.append((link, target.removesuffix(' (deleted)')))
            try:
                for fd in os.scandir(base/'fd'):
                    try:
                        target = os.readlink(fd.path)
                    except OSError:
                        continue
                    if _under(target, roots):
                        hits.append(('fd', target.removesuffix(' (deleted)')))
            except FileNotFoundError:
                pass
            if with_maps:
                try:
                    with open(base/'maps') as f:
                        for line in f:
                            p = line.split(None, 5)
                            if len(p) == 6 and _under(p[5].strip(), roots):
                                hits.append(('maps', p[5].strip().removesuffix(' (deleted)')))
                except FileNotFoundError:
                    pass
        except PermissionError:
            unreadable.append(int(entry.name))
            continue
        except (ProcessLookupError, FileNotFoundError):
            continue
        if hits:
            try:
                cmd = (base/'cmdline').read_bytes().replace(b'\0', b' ').decode(errors='replace')[:300]
            except OSError:
                cmd = ''
            st = start_time(entry.name, proc)
            refs.extend((int(entry.name), st, cmd, via, path) for via, path in hits)
    return refs, unreadable


def holders(roots, proc=PROC, include_self=False, with_maps=True):
    """Processes referencing anything under roots. Returns (holders, unreadable_pids)."""
    refs, unreadable = process_references(roots, proc, include_self, with_maps)
    by_pid = {}
    for pid, st, cmd, via, path in refs:
        row = by_pid.setdefault(pid, dict(pid=pid, start_time=st, cmd=cmd, via=set(), paths=set()))
        row['via'].add(via)
        row['paths'].add(path)
    found = [dict(r, via=sorted(r['via']), paths=sorted(r['paths'])[:5]) for r in by_pid.values()]
    return found, unreadable


class RunLease:
    """Held for the lifetime of a run: an exclusive flock on <dir>/.run.lock plus a
    lease file naming the exact process. Cleanup takes the same lock non-blocking
    and refuses the directory while it is held (or while the lease is alive)."""

    def __init__(self, directory):
        self.directory = Path(directory)
        self.fd = None

    def __enter__(self):
        self.directory.mkdir(parents=True, exist_ok=True)
        self.fd = os.open(self.directory/LOCK_NAME, os.O_RDWR | os.O_CREAT | os.O_NOFOLLOW, 0o644)
        fcntl.flock(self.fd, fcntl.LOCK_EX | fcntl.LOCK_NB)
        tmp = self.directory/(LEASE_NAME+'.tmp')
        tmp.write_text(json.dumps(lease_record())+'\n')
        os.replace(tmp, self.directory/LEASE_NAME)
        return self

    def __exit__(self, *exc):
        try:
            lease = self.directory/LEASE_NAME
            if lease.exists():
                record = json.loads(lease.read_text())
                record['released_unix'] = time.time()
                tmp = self.directory/(LEASE_NAME+'.tmp')
                tmp.write_text(json.dumps(record)+'\n')
                os.replace(tmp, lease)
        finally:
            fcntl.flock(self.fd, fcntl.LOCK_UN)
            os.close(self.fd)
        return False


def try_lock(directory):
    """Non-blocking exclusive flock on directory/.run.lock if it exists.

    Returns an fd to keep (and close) while working, None when there is no lock file,
    or raises BlockingIOError when someone holds it."""
    path = Path(directory)/LOCK_NAME
    try:
        fd = os.open(path, os.O_RDWR | os.O_NOFOLLOW)
    except FileNotFoundError:
        return None
    try:
        fcntl.flock(fd, fcntl.LOCK_EX | fcntl.LOCK_NB)
    except BlockingIOError:
        os.close(fd)
        raise
    return fd


def lease_state(directory, proc=PROC):
    """'none' | 'released' | 'alive' | 'stale' for directory/.run-lease.json."""
    path = Path(directory)/LEASE_NAME
    try:
        record = json.loads(path.read_text())
    except FileNotFoundError:
        return 'none', None
    except (OSError, ValueError):
        return 'unreadable', None
    if record.get('released_unix'):
        return 'released', record
    return ('alive' if lease_alive(record, proc) else 'stale'), record
