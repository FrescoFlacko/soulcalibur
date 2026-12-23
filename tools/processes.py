"""Bounded subprocesses, including compiler drivers and their grandchildren.

The outer invocation owns a session. Nested invocations inherit that group, so
timing out diagnose also stops wibo and its drivers. Only owned processes are
killed/reaped; concurrent jobs have distinct groups.
"""
import ctypes
import os
import signal
import subprocess
import time


def _members(group):
    from pathlib import Path
    found = []
    for path in Path('/proc').glob('[0-9]*/stat'):
        try:
            fields = path.read_text().rsplit(')', 1)[1].split()
            if int(fields[2]) == group:
                found.append(int(path.parent.name))
        except (OSError, ValueError, IndexError):
            pass
    return found


def _kill(group, proc, owner):
    if owner:
        try:
            os.killpg(group, signal.SIGKILL)
        except ProcessLookupError:
            pass
    else:
        # The outer group still owns these descendants on interruption. For an
        # inner timeout, terminate only this command's subtree, not its parent.
        from pathlib import Path
        children = {proc.pid}
        rows = []
        for path in Path('/proc').glob('[0-9]*/stat'):
            try:
                fields = path.read_text().rsplit(')', 1)[1].split()
                rows.append((int(path.parent.name), int(fields[1])))
            except (OSError, ValueError, IndexError):
                pass
        while True:
            more = {pid for pid, parent in rows if parent in children}
            if more <= children:
                break
            children |= more
        for pid in children:
            try:
                os.kill(pid, signal.SIGKILL)
            except ProcessLookupError:
                pass


def run(argv, *, timeout, env=None, **kwargs):
    """subprocess.run(capture_output=True) with owned group cleanup on *all* exits."""
    env = dict(os.environ if env is None else env)
    owner = env.get('DC_COMPILER_GROUP') != str(os.getpgrp())
    if owner:
        # Adopt orphaned drivers so they can be reaped after group termination.
        # Linux only; unsupported hosts still get process-group termination.
        try:
            ctypes.CDLL(None).prctl(36, 1, 0, 0, 0)  # PR_SET_CHILD_SUBREAPER
        except (OSError, AttributeError):
            pass
        env['DC_COMPILER_GROUP'] = 'new'
    capture = kwargs.pop('capture_output', False)
    if capture:
        kwargs.update(stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    # Child processes learn their group before they can spawn nested commands.
    if owner:
        argv = [os.environ.get('PYTHON', '/usr/bin/python3'), '-c',
                'import os,sys; os.environ["DC_COMPILER_GROUP"]=str(os.getpgrp()); '
                'os.execvpe(sys.argv[1],sys.argv[1:],os.environ)', *map(str, argv)]
    proc = subprocess.Popen(argv, env=env, start_new_session=owner, **kwargs)
    group = proc.pid if owner else os.getpgrp()
    try:
        stdout, stderr = proc.communicate(timeout=timeout)
        return subprocess.CompletedProcess(argv, proc.returncode, stdout, stderr)
    except BaseException:
        _kill(group, proc, owner)
        proc.communicate()
        raise
    finally:
        if owner:
            _kill(group, proc, True)
            # Reap only this session's adopted children. Never waitpid(-1).
            deadline = time.monotonic()+2
            while time.monotonic() < deadline:
                try:
                    pid, _ = os.waitpid(-group, os.WNOHANG)
                except ChildProcessError:
                    break
                if not pid:
                    time.sleep(0.01)
