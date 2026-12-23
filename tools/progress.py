#!/usr/bin/env python3
"""progress.py: where the decomp stands, from the matching registry. Run from the repo root.

A function counts as matching only when its C unit has a byte witness. The rows under "left" split the
rest by scope. tools/progress_history.py records the same numbers and draws them.
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import toolpath  # noqa: E402,F401
from progress_history import ROOT, current_registry, nameless, percent


def main():
    os.chdir(ROOT)
    result = current_registry()
    print('%-22s %10s %10s %10s %10s %9s' % ('', 'functions', 'matching', 'bytes', 'matching', 'of bytes'))
    for scope, label in (('all', 'everything'), ('game', 'game code'), ('SDK', 'SDK and C runtime')):
        row = result['scopes'][scope]
        functions, size = (row['total'][k]-row['no_C_form'][k] for k in ('functions', 'original_function_bytes'))
        done = row['matching_C']
        print('%-22s %10d %10d %10d %10d %8s%%' % (label, functions, done['functions'], size,
              done['original_function_bytes'], percent(done['original_function_bytes'], size)))
    no_c = result['scopes']['all']['no_C_form']
    named = sum(not nameless(r[2]) for r in result['functions'])
    print('no C form: %d functions, %d bytes (not in the rows above)' % (no_c['functions'], no_c['original_function_bytes']))
    print('named: %d of %d functions' % (named, len(result['functions'])))
    print('gates: '+', '.join('%s %s' % x for x in result.get('gate_status', {}).items()))


if __name__ == '__main__':
    main()
