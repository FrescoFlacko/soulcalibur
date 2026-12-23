#!/usr/bin/env python3
"""Make the shifted link (`make shift`) bootable, and optionally put it on a copy of the disc. Stdlib only.

    python3 tools/8-build/build_shifted_boot.py [--shift 0x20] [--out build/shift] [--gdi DISC.gdi --disc-out DIR]

The console loads 1ST_READ.BIN at 8C010000 and jumps to its first byte. The bootable image is therefore <shift> bytes
of nops followed by the image linked at 8C010000+<shift>, unchanged: the console runs through the nops into the
moved entry point, and every other byte is the one shift_verify.py checked. Nothing keeps its old address.

The heap needs no patch: system_init_hardware starts it at the end of the B section (a pointer that moved with the image)
and ends it at 8D000000, so it gets <shift> bytes smaller.
"""
import argparse
import json
import os
import subprocess
import sys

NOP = b'\x09\x00'


def main(argv=None):
    ap = argparse.ArgumentParser(description='Build a bootable shifted 1ST_READ.BIN')
    ap.add_argument('--shift', default='0x20', help='one of the shifts of the last `make shift` (0x20 or 0x40)')
    ap.add_argument('--out', default='build/shift', help='the output folder of shift_verify.py')
    ap.add_argument('--gdi', default='', help='source disc: also write a copy of it with the shifted executable')
    ap.add_argument('--disc-out', default='build/disc-shifted', help='folder for that copy')
    args = ap.parse_args(argv)

    shift = int(args.shift, 0)
    base = int(open('BASE').read().strip(), 16)
    with open('orig/1ST_READ.BIN', 'rb') as f:
        orig = f.read()
    report_path = os.path.join(args.out, 'report.json')
    if not os.path.isfile(report_path):
        sys.exit(f'[ERROR] {report_path} missing; run make shift first')
    with open(report_path) as f:
        report = json.load(f)
    if shift not in report['shifts']:
        sys.exit(f"[ERROR] no +0x{shift:x} link, only {', '.join('+0x%x' % s for s in report['shifts'])}")
    if report['bad_deltas'] or report['unkept']:
        sys.exit('[ERROR] the last make shift did not pass')
    with open(os.path.join(args.out, f"shift{report['shifts'].index(shift) + 1}.bin"), 'rb') as f:
        moved = f.read()
    if len(moved) != len(orig):
        sys.exit(f'[FAIL] the shifted link is {len(moved)} bytes, the original {len(orig)}')
    if moved[:2] != NOP:
        sys.exit('[FAIL] the shifted image does not start with the entry point')

    out_bin = os.path.join(args.out, 'shifted_boot.bin')
    image = NOP * (shift // 2) + moved
    with open(out_bin, 'wb') as f:
        f.write(image)
    print(f'[boot-shift] wrote {out_bin}: {shift} bytes of nops at 0x{base:08x}, then the +0x{shift:x} link '
          f'({len(image):,} bytes, image end 0x{base + len(image):08x})')

    if args.gdi:
        cmd = [sys.executable, 'tools/8-build/disc_patch.py', args.gdi, args.disc_out, f'1ST_READ.BIN={out_bin}']
        rc = subprocess.run(cmd).returncode
        if rc:
            sys.exit(rc)
        print(f'[boot-shift] disc with the +0x{shift:x} executable: {args.disc_out}')


if __name__ == '__main__':
    main()
