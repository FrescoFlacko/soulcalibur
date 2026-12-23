"""Bounded wibo invocations that never retry SDK diagnostics."""
import re
import subprocess
import time

import processes


_ERROR = re.compile(r'\([EF]\)|UNDEFINED|\*\*\s*[0-9]+|Invalid command parameter', re.I)
_WARNING = re.compile(r'\(W\)', re.I)
_WARNING_CODE = re.compile(r'(?:^|[\s:])([0-9]+)\s*$')
_SHC50_BANNER = '*** Analyzing Source Program (f) ***'
_CRASH = re.compile(r'^\s*(?:wibo:|Segmentation fault|Aborted)(?=\s|\(|$)', re.I | re.M)
_CRASH_STATUSES = (132, 134, 135, 139)


def _text(output):
    # TimeoutExpired may have bytes even if the command was run with text=True.
    return output.decode(errors='replace') if isinstance(output, bytes) else (output or '')


def process_output(result):
    """Combine captured stdout and stderr from a result or TimeoutExpired."""
    stdout, stderr = _text(result.stdout), _text(result.stderr)
    return stdout + ('\n' if stdout and stderr and not stdout.endswith('\n') else '') + stderr


def has_sdk_diagnostic(output, *, allowed_warnings=()) -> bool:
    """True on any SDK error or warning not allowed by numeric code."""
    allowed = {int(code) for code in allowed_warnings}
    for line in _text(output).splitlines():
        if line == _SHC50_BANNER:
            continue
        if _ERROR.search(line):
            return True
        for warning in _WARNING.finditer(line):
            code = _WARNING_CODE.search(line, 0, warning.start())
            if code is None or int(code[1]) not in allowed:
                return True
    return False


def is_transient_wibo_failure(returncode, output, *, timed_out=False, allowed_warnings=()) -> bool:
    """Classify a failed attempt, preferring SDK diagnostics to crash evidence."""
    if has_sdk_diagnostic(output, allowed_warnings=allowed_warnings):
        return False
    if timed_out:
        return True
    # 124/137 alone are ordinary exit statuses, not evidence of a timeout.
    if returncode in (0, 124, 137):
        return False
    return returncode < 0 or returncode in _CRASH_STATUSES or bool(_CRASH.search(_text(output)))


def run_wibo(tool_path, args, *, env=None, cwd=None, timeout=45, retries=2,
             allowed_warnings=(), command_fn=None) -> subprocess.CompletedProcess:
    """Run an SDK tool under wibo and retry transient failures at most `retries` times."""
    if retries < 0:
        raise ValueError('retries must be nonnegative')
    command_fn = processes.run if command_fn is None else command_fn
    argv = ['wibo', str(tool_path), *map(str, args)]
    allowed_warnings = tuple(allowed_warnings)
    for attempt in range(retries + 1):
        try:
            result = command_fn(argv, env=env, cwd=cwd, timeout=timeout,
                                stdin=subprocess.DEVNULL, capture_output=True, text=True)
        except subprocess.TimeoutExpired as exc:
            if attempt == retries or not is_transient_wibo_failure(
                    None, process_output(exc), timed_out=True, allowed_warnings=allowed_warnings):
                raise
        else:
            if attempt == retries or not is_transient_wibo_failure(
                    result.returncode, process_output(result), allowed_warnings=allowed_warnings):
                result.wibo_retries = attempt
                return result
        time.sleep(0.05 * (attempt + 1))
