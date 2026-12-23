#!/usr/bin/env python3
"""make dc-verify: boot the Dreamcast GCC port (build/dc/disc) in Flycast 2.7 and check it.

    FLYCAST_EXE=/path/to/flycast python3 dc/dc_verify.py [--retail "your disc.gdi"] [--runs battle,menus] [--jobs N]

Each run is one scenario of dc/dc_verify.lua, a script that presses buttons and reads the game's memory:
  battle    title, main menu, character select, then --combat seconds of an arcade match
  menus     main-menu entries, entered and left again
  attract   no input: logos, opening, title and the exhibition

--retail (GDI=... with make) names your own disc, which is only read. Two more scenarios then run on both discs:
  opening   the random numbers and the scene state equal at every frame, and pixel-identical pictures
  lockstep  a match from fixed random numbers that nobody plays: both fighters' position and life bits, the round
            state and the random numbers equal at every sampled tick, and pixel-identical pictures

Reports go to build/dc/verify/, screenshots to build/dc/verify_screenshots/ (gitignored). A Windows flycast.exe run
from WSL needs its files on a Windows drive: discs, copies of the Flycast folder (one per parallel run) and output are
staged in --stage (default: $DC_VERIFY_STAGE or C:\\Users\\<you>\\sc-dc-port-verify), then the output is copied back.
Only Flycasts this script started are ever closed (found by the unique name of their script).
Exit status: 0 when every check passes, 1 when one fails, 2 for bad input.
"""
import argparse
import json
import os
import re
import shutil
import struct
import subprocess
import sys
import time
import zlib
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
LUA = Path(__file__).resolve().with_name('dc_verify.lua')
ALONE = ('battle', 'menus', 'attract')              # judged by their own checks
AGAINST_RETAIL = ('opening', 'lockstep')            # run on both discs and compared
MAX_SECONDS = {'attract': 260, 'opening': 200}      # emulated; the others stop by themselves
VISITS = '6,7,9,11'                                 # art gallery, practice, options, mission battle
SYMBOLS = ('_syTmrGenGetCount', '_syTmrGetCount', '_game_update_frame', '_vmu_lcd_update')
WINDOWS = Path('/mnt/c/Windows/System32')
EXIT_GRACE = 20                                     # seconds between the END line and closing a Flycast that stays
SILENCE = 15                                        # seconds without a new log line: Flycast itself hangs
ATTEMPTS = 2                                        # a silent run is repeated once, from empty memory cards
MAX_SHIFT = 3
MISSED = 0.02                                       # of a match's V-blanks may pass without a new frame


# files ------------------------------------------------------------------------------------------------------------

def copy_tree(src, dst):
    """Copy files only (no permission bits or times: a Windows drive under WSL refuses to set them)."""
    dst.mkdir(parents=True, exist_ok=True)
    for f in Path(src).iterdir():
        if f.is_dir():
            copy_tree(f, dst / f.name)
        else:
            shutil.copyfile(f, dst / f.name)


def replace_tree(src, dst):
    if dst.exists():
        shutil.rmtree(dst)
    copy_tree(src, dst)


def gdi_tracks(gdi):
    """[(track path, name in a flat copy)] of a .gdi; the tracks may be in another folder."""
    out = []
    for line in Path(gdi).read_text().splitlines()[1:]:
        m = re.match(r'\s*\d+\s+\d+\s+\d+\s+\d+\s+(?:"([^"]+)"|(\S+))', line)
        if m:
            p = Path(gdi).parent / (m[1] or m[2]).replace('\\', '/')
            out.append((p, p.name))
    return out


def stage_disc(gdi, folder, keep):
    """A flat copy of the disc; with keep, one that is already there with the same names and sizes is used."""
    tracks = gdi_tracks(gdi)
    out = folder / Path(gdi).name
    if not (keep and out.is_file() and all((folder / n).is_file() and (folder / n).stat().st_size == p.stat().st_size
                                           for p, n in tracks)):
        if folder.exists():
            shutil.rmtree(folder)
        folder.mkdir(parents=True)
        for p, n in tracks:
            shutil.copyfile(p, folder / n)
        text = re.sub(r'"[^"]*[/\\]([^"/\\]+)"', r'"\1"', Path(gdi).read_text())
        out.write_text(text)
    return out


def default_stage():
    if os.environ.get('DC_VERIFY_STAGE'):
        return Path(os.environ['DC_VERIFY_STAGE'])
    users = Path('/mnt/c/Users')
    if users.is_dir():
        user = os.environ.get('WINUSER') or next((p.name for p in users.iterdir()
                                                  if p.name not in ('Default', 'Public', 'All Users', 'Default User')
                                                  and (p / 'AppData').is_dir()), None)
        if user:
            return users / user / 'sc-dc-port-verify'
    return None


def elf_symbol(path, name):
    """Address of a symbol in a 32-bit little-endian ELF file, or None."""
    d = Path(path).read_bytes()
    shoff, = struct.unpack_from('<I', d, 32)
    size, count = struct.unpack_from('<2H', d, 46)
    sections = [struct.unpack_from('<10I', d, shoff + i * size) for i in range(count)]
    for s in sections:
        if s[1] != 2:                               # SHT_SYMTAB
            continue
        strings = sections[s[6]][4]
        for at in range(s[4], s[4] + s[5], 16):
            n, value = struct.unpack_from('<2I', d, at)
            if n and d[strings + n:strings + n + len(name) + 1] == name.encode() + b'\0':
                return value
    return None


# Flycast ----------------------------------------------------------------------------------------------------------

def winpath(path):
    return subprocess.run(['wslpath', '-w', str(path)], check=True, capture_output=True, text=True).stdout.strip()


def windows_processes(tag):
    """PIDs of the flycast.exe processes whose command line names our script."""
    cmd = ("Get-CimInstance Win32_Process -Filter \"Name='flycast.exe'\" | "
           "Where-Object { $_.CommandLine -like '*%s*' } | ForEach-Object { $_.ProcessId }" % tag)
    out = subprocess.run([str(WINDOWS / 'WindowsPowerShell/v1.0/powershell.exe'), '-NoProfile', '-Command', cmd],
                         capture_output=True, text=True, cwd='/mnt/c').stdout
    return [int(x) for x in out.split() if x.isdigit()]


def kill_windows(tag):
    """Close our Flycast: a normal close request, then a forced one after 10 s."""
    for force in ([], ['/F']):
        pids = windows_processes(tag)
        for pid in pids:
            subprocess.run([str(WINDOWS / 'taskkill.exe'), *force, '/PID', str(pid)], capture_output=True, cwd='/mnt/c')
        for _ in range(10 if pids else 0):
            if not windows_processes(tag):
                break
            time.sleep(1)


HIDE = r"""
Add-Type @'
using System; using System.Runtime.InteropServices; using System.Text;
public class Win {
  public delegate bool Each(IntPtr h, IntPtr l);
  [DllImport("user32")] static extern bool EnumWindows(Each e, IntPtr l);
  [DllImport("user32")] static extern uint GetWindowThreadProcessId(IntPtr h, out int pid);
  [DllImport("user32", CharSet = CharSet.Unicode)] static extern int GetWindowText(IntPtr h, StringBuilder s, int n);
  [DllImport("user32")] static extern bool ShowWindowAsync(IntPtr h, int c);
  public static int Hide(int pid) {
    int n = 0;
    EnumWindows((h, l) => {
      int p; GetWindowThreadProcessId(h, out p);
      var s = new StringBuilder(200); GetWindowText(h, s, 200);
      if (p == pid && s.ToString().StartsWith("Flycast")) { ShowWindowAsync(h, 0); n++; }
      return true; }, IntPtr.Zero);
    return n; } }
'@
for ($i = 0; $i -lt 40; $i++) {
  $p = Get-CimInstance Win32_Process -Filter "Name='flycast.exe'" | ? { $_.CommandLine -like '*TAG*' } | select -First 1
  if ($p -and [Win]::Hide($p.ProcessId)) { 'hidden'; exit 0 }
  Start-Sleep -Milliseconds 500
}
'no window found'
exit 1
"""


def hide_window(tag, log):
    """Hide our Flycast's window. Flycast 2.7 can loop forever on a paint message of a window that Windows does not
    show (its log simply stops); a hidden window gets none."""
    return subprocess.Popen([str(WINDOWS / 'WindowsPowerShell/v1.0/powershell.exe'), '-NoProfile', '-Command',
                             HIDE.replace('TAG', tag)], stdin=subprocess.DEVNULL, stdout=log, stderr=log, cwd='/mnt/c')


def finished(log):
    """Has the script written its END line? A Windows drive can refuse a read while the log grows: then not yet."""
    try:
        with open(log, 'rb') as f:
            f.seek(max(0, os.path.getsize(log) - 4096))
            return b'\nEND ' in f.read()
    except OSError:
        return False


def run_flycast(flycast, gdi, out, scenario, args, symbols):
    """One run; leaves out/<scenario>.log and out/screenshots/. {'wall_seconds', 'timed_out', 'leftover'}"""
    out.mkdir(parents=True, exist_ok=True)
    shots = out / 'screenshots'
    shots.mkdir(exist_ok=True)
    log = out / f'{scenario}.log'
    tag = f'sc_verify_{os.getpid()}_{out.name}.lua'
    script = flycast.parent / tag
    shutil.copyfile(LUA, script)
    plain = {'SC_VERIFY_SCENARIO': scenario, 'SC_VERIFY_COMBAT': args.combat, 'SC_VERIFY_VISITS': args.visits,
             'SC_VERIFY_MAX': args.max or MAX_SECONDS.get(scenario, 600), 'SC_VERIFY_SYMBOLS': symbols,
             **({'SC_VERIFY_POKE': args.poke} if args.poke else {}),
             **({'SC_VERIFY_RECORD': args.record} if args.record else {}),
             **({'SC_VERIFY_DUMP': 1} if args.dump else {}), **({'SC_VERIFY_RAM': args.ram} if args.ram else {})}
    paths = {'SC_VERIFY_LOG': log, 'SC_VERIFY_SHOTS': shots}
    env = {**os.environ, **{k: str(v) for k, v in {**plain, **paths}.items()}}
    windows = flycast.suffix.lower() == '.exe'
    disc = str(gdi)
    if windows:
        disc = winpath(gdi)
        env['WSLENV'] = ':'.join([*plain, *(p + '/p' for p in paths)])      # /p: WSL path to Windows path
    cmd = [str(flycast), '-config', 'config:LuaFileName=' + tag, '-config', 'config:rend.vsync=no',
           '-config', 'config:rend.EmulateFramebuffer=yes', '-config', 'config:Dreamcast.Cable=0',             # VGA
           '-config', 'config:rend.ThreadedRendering=no', *(x for c in args.config for x in ('-config', c)), disc]
    started, ended, proc, hider = time.time(), None, None, None
    size, grew, silent = 0, started + 15, False     # it may take a while to start
    try:
        with open(out / 'flycast.txt', 'w') as console:
            proc = subprocess.Popen(cmd, cwd=flycast.parent, env=env, stdout=console, stderr=subprocess.STDOUT)
            if windows:
                hider = hide_window(tag, console)
            while proc.poll() is None:
                now = time.time()
                if ended is None and finished(log):
                    ended = now
                if log.is_file() and log.stat().st_size != size:
                    size, grew = log.stat().st_size, now
                if ended is None and now - grew > SILENCE:
                    silent = True
                    break
                if now - started > args.timeout or (ended is not None and now - ended > EXIT_GRACE):
                    break
                time.sleep(1)
    finally:
        if windows:
            kill_windows(tag)
        if hider is not None:
            hider.wait()
        if proc is not None and proc.poll() is None:
            proc.terminate()
            try:
                proc.wait(10)
            except subprocess.TimeoutExpired:
                proc.kill()
        leftover = windows_processes(tag) if windows else []
        script.unlink(missing_ok=True)
    return {'wall_seconds': round(time.time() - started, 1), 'timed_out': not finished(log), 'leftover': leftover,
            'silent': silent}


# pictures ---------------------------------------------------------------------------------------------------------

def fb_to_rgb(path):
    """(width, rows of RGB bytes) of a framebuffer dump: 0555, 565, 888 packed or 0888, two fields interleaved."""
    header, body = Path(path).read_bytes().split(b'\n', 1)
    f = dict(kv.split('=') for kv in header.decode().split()[1:])
    depth = (int(f['ctrl'], 16) >> 2) & 3
    line_bytes, lines, fields = int(f['words']) * 4, int(f['lines']), int(f['fields'])
    bpp = (2, 2, 3, 4)[depth]
    width = line_bytes // bpp
    rows = []
    for y in range(lines):
        for k in range(fields):
            raw = body[(k * lines + y) * line_bytes:(k * lines + y + 1) * line_bytes]
            line = bytearray(3 * width)
            if bpp == 2:
                px = struct.unpack(f'<{width}H', raw)
                if depth == 0:
                    line[0::3] = bytes((v >> 10 & 31) << 3 | (v >> 12 & 7) for v in px)
                    line[1::3] = bytes((v >> 5 & 31) << 3 | (v >> 7 & 7) for v in px)
                else:
                    line[0::3] = bytes((v >> 11) << 3 | v >> 13 for v in px)
                    line[1::3] = bytes((v >> 5 & 63) << 2 | (v >> 9 & 3) for v in px)
                line[2::3] = bytes((v & 31) << 3 | (v >> 2 & 7) for v in px)
            else:
                end = width * bpp
                line[0::3], line[1::3], line[2::3] = raw[2:end:bpp], raw[1:end:bpp], raw[0:end:bpp]
            rows.append(bytes(line))
    return width, rows


def write_png(path, width, rows):
    def chunk(kind, payload):
        return struct.pack('>I', len(payload)) + kind + payload + struct.pack('>I', zlib.crc32(kind + payload))
    path.write_bytes(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', width, len(rows), 8, 2, 0, 0, 0))
                     + chunk(b'IDAT', zlib.compress(b''.join(b'\0' + r for r in rows), 6)) + chunk(b'IEND', b''))


def convert_shots(folder):
    out = []
    for fb in sorted(folder.glob('*.fb')):
        width, rows = fb_to_rgb(fb)
        write_png(fb.with_suffix('.png'), width, rows)
        every = b''.join(rows[::4])
        lit = sum(1 for v in every if v > 16) / max(1, len(every))
        out.append({'png': fb.with_suffix('.png').name, 'width': width, 'height': len(rows), 'lit': round(lit, 4)})
        fb.unlink()
    return out


# checks -----------------------------------------------------------------------------------------------------------

def parse_log(path):
    samples, events, end = [], [], None
    for line in Path(path).read_text(errors='replace').splitlines() if Path(path).is_file() else []:
        kind = line.split(' ', 1)[0]
        if kind in ('S', 'C', 'F'):
            samples.append(dict(kv.split('=', 1) for kv in line.split()[1:] if '=' in kv))
        elif kind == 'E':
            events.append(line[2:])
        elif kind == 'END':
            end = dict(kv.split('=', 1) for kv in line.split()[1:])
    return samples, events, end


def checks_for(scenario, retail, samples, events, end, shots):
    end = end or {}
    modes = {int(m) for m in end.get('modes', '').split('/') if m}
    frames = [int(s['frame']) for s in samples]
    checks = {
        'script_finished': bool(end),
        'expected_build': end.get('build') == ('shc' if retail else 'gcc'),
        'no_lua_errors': not any('LUA_ERROR' in e for e in events),
        'main_loop_runs': len(set(frames)) > 1,
        'no_stalls': end.get('stalls') == '0',
        'screenshots_not_blank': bool(shots) and sum(s['lit'] > 0.005 for s in shots) >= 0.8 * len(shots),
    }
    if scenario in ('battle', 'lockstep'):
        checks['full_speed'] = int(end.get('missed', 1 << 30)) <= MISSED * int(end.get('combat_frames', 0))
    if scenario == 'battle':
        life = [float(x) for x in end.get('life_min', '240,240').split(',')]
        checks.update({
            'menu_select_match': {11, 15, 1} <= modes,
            'fought_long_enough': end.get('reason') == 'combat_done',
            'full_life_seen': any(s['life'] == '240.00,240.00' for s in samples if s['mode'] == '1'),
            'damage_done': min(life) < 240,
            'both_fighters_moved': all(float(x) > 1 for x in end.get('moved', '0,0').split(',')),
            'sound_plays': int(end.get('aica_max', 0)) > 0,
        })
    elif scenario == 'menus':
        entered, left = (sum(f'MENU {w}' in e for e in events) for w in ('entered', 'left'))
        checks.update({'menus_entered': entered >= 2, 'menus_left': left == entered,
                       'reached_the_end': end.get('reason') == 'menus_done'})
    elif scenario == 'attract':
        checks.update({'opening_title_exhibition': {71, 9, 23} <= modes,
                       'reached_the_end': end.get('reason') == 'exhibition_seen'})
    elif scenario == 'opening':
        checks['reached_every_frame'] = end.get('reason') == 'opening_done'
    elif scenario == 'lockstep':
        checks['fought_long_enough'] = end.get('reason') == 'combat_done'
    return checks


def lockstep(a, b):
    """(equal samples, compared samples, the first pair that differs or None) of two logs, by game frame."""
    la, lb = ({line.split(' ', 2)[1]: line for line in Path(p).read_text(errors='replace').splitlines()
               if line.startswith('L ')} for p in (a, b))
    pairs = [(la[t], lb[t]) for t in la if t in lb]
    n = next((i for i, (x, y) in enumerate(pairs) if x != y), len(pairs))
    return n, len(pairs), None if n == len(pairs) else pairs[n]


def frame_runs(dir_a, dir_b):
    """{first frame: (shift, equal frames, compared frames)} of the consecutive frames both runs dumped."""
    both = []
    for d in (dir_a, dir_b):
        frames = {}
        for png in sorted(Path(d).glob('*.png')):
            m = re.search(r'(?:opening|lockstep)_(\d+)_(\d+)$', png.stem)
            if m:
                frames[int(m[1]), int(m[2])] = png.read_bytes()
        both.append(frames)
    a, b = both
    groups, out = [], {}
    for key in sorted(set(a) & set(b)):
        if groups and groups[-1][-1] == (key[0], key[1] - 1):
            groups[-1].append(key)
        else:
            groups.append([key])
    for group in groups:
        best = (0, -1, 0)
        for shift in sorted(range(-MAX_SHIFT, MAX_SHIFT + 1), key=abs):
            pairs = [(k, (k[0], k[1] - shift)) for k in group if (k[0], k[1] - shift) in group]
            equal = sum(a[y] == b[x] for x, y in pairs)
            if pairs and equal * max(best[2], 1) > best[1] * len(pairs):
                best = (shift, equal, len(pairs))
        out['%d_%05d' % group[0]] = best
    return out


def compare(scenario, retail, port):
    """(passed, [report line])"""
    lines, ok = [], True
    logs = [d / f'{scenario}.log' for d in (retail, port)]
    equal, total, first = lockstep(*logs)
    lines.append(f'{equal} of {total} samples identical' + (' before the first difference:' if first else ''))
    lines += first or ()
    ok = total > 0 and equal == total
    groups = frame_runs(retail / 'screenshots', port / 'screenshots')
    for name, (shift, equal, total) in groups.items():
        lines.append(f'from frame {name}: {equal} of {total} frames pixel-identical, {shift:+d} frames apart')
    return ok and bool(groups) and all(e == n for _s, e, n in groups.values()), lines


def plan(runs, retail):
    """[(run name, scenario, on the retail disc?)] in the order they are started."""
    out = []
    for scenario in runs:
        if scenario in AGAINST_RETAIL:
            out += [(f'{scenario}_retail', scenario, True), (f'{scenario}_port', scenario, False)] if retail else []
        else:
            out.append((scenario, scenario, False))
    return out


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--flycast', default=os.environ.get('FLYCAST_EXE'), help='Flycast 2.7 executable ($FLYCAST_EXE)')
    ap.add_argument('--gdi', type=Path, help='disc to test (default: the one in build/dc/disc)')
    ap.add_argument('--elf', type=Path, default=ROOT / 'build/dc/1ST_READ.elf', help='its symbols (for lockstep)')
    ap.add_argument('--retail', type=Path, help='your own disc, to compare with')
    ap.add_argument('--runs', default=','.join(ALONE + AGAINST_RETAIL), help='comma-separated scenarios (default: all)')
    ap.add_argument('--combat', type=int, default=60, help='seconds of a running round in battle and lockstep')
    ap.add_argument('--visits', default=VISITS, help='main-menu entries of the menus run')
    ap.add_argument('--max', type=int, help='emulated seconds before a run gives up')
    ap.add_argument('--dump', action='store_true', help='lockstep: also dump g_system, g_fighters and g_match')
    ap.add_argument('--config', action='append', default=[], help='more Flycast settings (log:SH4=yes)')
    ap.add_argument('--poke', help='debugging: write words (vb:address:word,..., address and word in hex)')
    ap.add_argument('--record', help='debugging: 8 words to log every frame of opening or lockstep (address,..., in hex)')
    ap.add_argument('--cards', type=Path, help='folder with memory card files (*vmu_save_*.bin) to start with')
    ap.add_argument('--ram', help='debugging: dump the data and BSS at these V-blanks (vb,vb,...)')
    ap.add_argument('--jobs', type=int, help='Flycasts at a time (default: 3 with a Windows flycast.exe, else 1)')
    ap.add_argument('--timeout', type=int, default=900, help='wall-clock seconds for one run')
    ap.add_argument('--out', type=Path, default=ROOT / 'build/dc/verify')
    ap.add_argument('--screens', type=Path, default=ROOT / 'build/dc/verify_screenshots')
    ap.add_argument('--stage', type=Path, help='folder on a Windows drive, for a flycast.exe')
    ap.add_argument('--retail-alone', action='store_true', help='run the other scenarios on your own disc instead')
    args = ap.parse_args(argv)
    if not args.flycast or not Path(args.flycast).is_file():
        ap.error('Flycast 2.7 not found: pass --flycast or set FLYCAST_EXE')
    gdi = args.gdi or next(iter(sorted((ROOT / 'build/dc/disc').glob('*.gdi'))), None)
    if gdi is None or not gdi.is_file():
        ap.error('no disc: make dc-disc GDI="your disc.gdi" first')
    if args.gdi is None and args.elf.is_file() and args.elf.stat().st_mtime > gdi.stat().st_mtime:
        ap.error('build/dc/disc is older than the build: make dc-disc GDI="your disc.gdi" again')
    if args.retail and not args.retail.is_file():
        ap.error(f'{args.retail} is not a file')
    runs = [r.strip() for r in args.runs.split(',') if r.strip()]
    if set(runs) - {*ALONE, *AGAINST_RETAIL}:
        ap.error('unknown run: ' + ', '.join(sorted(set(runs) - {*ALONE, *AGAINST_RETAIL})))
    todo = plan(runs, args.retail)
    if args.retail_alone:
        todo = [(n, s, True) if s in ALONE else (n, s, r) for n, s, r in todo]
    if not todo:
        ap.error('opening and lockstep compare with your own disc: name it with --retail')
    symbols = ','.join(str(elf_symbol(args.elf, t) or '') for t in SYMBOLS) if args.elf.is_file() else ''
    flycast = Path(args.flycast).resolve()
    windows = flycast.suffix.lower() == '.exe'
    jobs = args.jobs or (3 if windows else 1)       # one Flycast folder per run; a native Flycast has one per user
    discs = {False: gdi.resolve(), True: args.retail and args.retail.resolve()}
    outputs = args.out
    if windows:
        stage = args.stage or default_stage()
        if stage is None:
            ap.error('a Windows flycast.exe needs --stage on a Windows drive (/mnt/c/...)')
        for retail, folder in ((False, 'disc'), (True, 'retail')):
            if discs[retail] and any(r == retail for _n, _s, r in todo):    # your own disc never changes: copied once
                discs[retail] = stage_disc(discs[retail], stage / folder, keep=retail)
        outputs = stage / 'runs'
    for folder in {outputs, args.out, args.screens}:
        if folder.exists():
            shutil.rmtree(folder)
        folder.mkdir(parents=True)

    def one(item):
        name, scenario, retail = item
        exe = flycast
        for attempt in range(1, ATTEMPTS + 1):
            if windows:                             # a fresh copy each time: the memory cards start empty
                replace_tree(flycast.parent, stage / 'flycast' / name)
                exe = stage / 'flycast' / name / flycast.name
                if args.cards:
                    (exe.parent / 'data').mkdir(exist_ok=True)
                    for card in args.cards.glob('*.bin'):
                        shutil.copyfile(card, exe.parent / 'data' / card.name)
            report = run_flycast(exe, discs[retail], outputs / name, scenario, args, symbols)
            if not report['silent']:
                break
            print(f'dc-verify {name}: Flycast stopped responding, attempt {attempt} of {ATTEMPTS}', flush=True)
            if attempt < ATTEMPTS:
                shutil.rmtree(outputs / name)
        report['attempts'] = attempt
        if (exe.parent / 'flycast.log').is_file():
            shutil.copyfile(exe.parent / 'flycast.log', outputs / name / 'flycast.log')
        if outputs != args.out:
            replace_tree(outputs / name, args.out / name)
        folder = args.out / name
        shots = convert_shots(folder / 'screenshots')
        samples, events, end = parse_log(folder / f'{scenario}.log')
        checks = checks_for(scenario, retail, samples, events, end, shots)
        checks['no_stray_flycast'] = not report['leftover']
        report.update(scenario=scenario, end=end, events=events, screenshots=shots, checks=checks)
        (folder / f'{scenario}.json').write_text(json.dumps(report, indent=1) + '\n')
        for s in shots:
            shutil.copyfile(folder / 'screenshots' / s['png'], args.screens / f"{name}_{s['png']}")
        bad = [k for k, v in checks.items() if not v]
        print(f"dc-verify {name}: {'FAIL' if bad else 'PASS'}, {len(checks)} checks, {report['wall_seconds']} s"
              + (f" (failed: {', '.join(bad)})" if bad else ''), flush=True)
        return name, {'passed': not bad, 'checks': checks}

    with ThreadPoolExecutor(jobs) as pool:
        results = dict(pool.map(one, todo))
    for scenario in AGAINST_RETAIL:
        if f'{scenario}_port' in results:
            ok, lines = compare(scenario, args.out / f'{scenario}_retail', args.out / f'{scenario}_port')
            results[f'{scenario}_compared'] = {'passed': ok, 'output': lines}
            print(f"dc-verify {scenario}, port against retail: {'PASS' if ok else 'FAIL'}\n  " + '\n  '.join(lines))
    ok = all(r['passed'] for r in results.values())
    if not args.retail and set(runs) & set(AGAINST_RETAIL):
        print('dc-verify: no --retail disc (GDI=... with make): opening and lockstep were left out')
    (args.out / 'dc_verify.json').write_text(json.dumps({'passed': ok, 'runs': results}, indent=1) + '\n')
    print(f"dc-verify: {'PASS' if ok else 'FAIL'}; report {args.out}/dc_verify.json, screenshots {args.screens}/")
    return 0 if ok else 1


if __name__ == '__main__':
    sys.exit(main())
