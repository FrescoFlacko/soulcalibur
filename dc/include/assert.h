/* dc/include/assert.h - freestanding <assert.h> for SH4ZAM (the sh-elf toolchain ships no libc).
   The game has no abort path to report through; assertions compile out as in a release build. */
#ifndef DC_ASSERT_H
#define DC_ASSERT_H
#define assert(expr) ((void)0)
#if !defined(__cplusplus) && defined(__STDC_VERSION__) && __STDC_VERSION__ >= 201112L
#define static_assert _Static_assert
#endif
#endif
