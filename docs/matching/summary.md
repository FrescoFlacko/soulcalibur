<!-- matching-registry:start -->
| Scope | Matching C functions / can-be-C | Matching C function bytes / can-be-C |
|---|---:|---:|
| all | 3,774 / 3,804 (99.21%) | 1,119,120 / 1,137,338 (98.40%) |
| game | 2,404 / 2,428 (99.01%) | 933,840 / 951,818 (98.11%) |
| SDK | 1,370 / 1,376 (99.56%) | 185,280 / 185,520 (99.87%) |

Of the Matching C functions, 70 (32,312 bytes) are in units that use `#pragma inline_asm` helpers for instructions SHC cannot emit from C (FPU bank/matrix).

| Exclusive provenance | Functions | Original function bytes |
|---|---:|---:|
| matching_C | 3,774 | 1,119,120 |
| unverified_C_unit | 0 | 0 |
| excluded_source | 0 | 0 |
| retained_asm_C_reference | 0 | 0 |
| retained_asm_no_C | 30 | 18,218 |
| retained_no_C_form | 124 | 13,756 |

Only C units with source-bound byte witnesses count. Mixed C/asm MATCH is not full-C coverage. Original function sizes include literal pools. Pipeline bytes outside listed function ranges receive no function-byte credit; this is not an instruction-only byte count.

RELOCATION SHIFT ONLY: uniform shift of the matching link, variables included, proven statically (make shift: +0x20 and +0x40, 0 bad deltas, 0 unexplained fixed addresses); running the moved image UNTESTED; a non-uniform relink (functions moving relative to each other) UNPROVEN.
<!-- matching-registry:end -->
