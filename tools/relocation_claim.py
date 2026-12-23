"""The relocation claim for SoulCalibur, worded once for every tool that prints or renders it. Stdlib only.

What is proven: the matching link moves as a whole, code, data and variables (`make shift`, docs/shift-relocatability.md).
What is not: that the moved image runs (no emulator run is recorded yet), and a non-uniform relink, where functions move
relative to each other. This is static text; `make shift` is the test behind it.
"""

STATUS = 'SHIFT ONLY'
DETAIL = ('uniform shift of the matching link, variables included, proven statically (make shift: +0x20 and +0x40, '
          '0 bad deltas, 0 unexplained fixed addresses); running the moved image UNTESTED; a non-uniform relink '
          '(functions moving relative to each other) UNPROVEN')
SENTENCE = 'RELOCATION %s: %s.' % (STATUS, DETAIL)
MARKDOWN = '**%s**' % SENTENCE
