/*
 * dc/dc_machine.h - the Hitachi SHC machine intrinsics (<umachine.h>, <machine.h>) for sh-elf-gcc.
 *
 * Force-included (-include dc/dc_machine.h) into every unit of the modern Dreamcast build
 * (make -f dc/Makefile; docs/dc-gcc-port.md). src/ is never edited: SHC knows the _builtin_*
 * names natively, gcc gets them from here. Units that declare one of these names themselves
 * get that declaration cut from their build/dc/src scratch copy by tools/dc_gcc_prepare.py
 * when it conflicts with the definition below.
 *
 * Two kinds of definitions:
 *   - control registers, traps, cache and scalar FPU instructions: static inline SH-4 asm,
 *     instruction for instruction what SHC emits for the builtin;
 *   - FIPR: inline asm too, with the vector elements in SHC's order (bit-exact sums);
 *   - FTRV and the XMTRX load/store (ld_ext/st_ext): SH4ZAM, out of line in
 *     dc/dc_sh4zam_glue.c (built with C11; SH4ZAM's headers are not C89-clean).
 *
 * The game keeps state in XMTRX (the back FPU bank) across calls between its retained asm
 * renderer and C. gcc never allocates XF0-XF15, so the real XMTRX is the matrix every
 * piece of code sees, exactly as in the retail build.
 *
 * C89-compatible: included before every unit, all of which are compiled -std=gnu89.
 */
#ifndef DC_MACHINE_H
#define DC_MACHINE_H

#if !defined(TARGET_DC_GCC)
#error "dc/dc_machine.h is the sh-elf-gcc port header; build with make -f dc/Makefile"
#endif

#define DC_INLINE static __inline__ __attribute__((always_inline, unused))

/* ---- status register: interrupt mask, CPU control ---- */

DC_INLINE int _builtin_get_cr(void)
{
    int sr;
    __asm__ __volatile__("stc sr,%0" : "=r"(sr));
    return sr;
}

DC_INLINE void _builtin_set_cr(int sr)
{
    __asm__ __volatile__("ldc %0,sr" : : "r"(sr) : "memory", "t");
}

DC_INLINE int _builtin_get_imask(void)
{
    return (_builtin_get_cr() >> 4) & 15;
}

DC_INLINE void _builtin_set_imask(int mask)
{
    _builtin_set_cr((_builtin_get_cr() & ~0xf0) | ((mask & 15) << 4));
}

/* ---- base registers ---- */

DC_INLINE void *_builtin_get_vbr(void)
{
    void *vbr;
    __asm__ __volatile__("stc vbr,%0" : "=r"(vbr));
    return vbr;
}

DC_INLINE void _builtin_set_vbr(void *base)
{
    __asm__ __volatile__("ldc %0,vbr" : : "r"(base) : "memory");
}

DC_INLINE void *_builtin_get_gbr(void)
{
    void *gbr;
    __asm__ __volatile__("stc gbr,%0" : "=r"(gbr));
    return gbr;
}

DC_INLINE void _builtin_set_gbr(void *base)
{
    __asm__ __volatile__("ldc %0,gbr" : : "r"(base) : "memory");
}

/* ---- FPU status/control ---- */

DC_INLINE int _builtin_get_fpscr(void)
{
    int fpscr;
    __asm__ __volatile__("sts fpscr,%0" : "=r"(fpscr));
    return fpscr;
}

DC_INLINE void _builtin_set_fpscr(int fpscr)
{
    __asm__ __volatile__("lds %0,fpscr" : : "r"(fpscr) : "memory");
}

/* ---- atomics, traps, cache, power ---- */

/* TAS.B @Rn: T = (*addr == 0), then *addr |= 0x80; SHC returns T. */
DC_INLINE int _builtin_tas(char *address)
{
    int t;
    __asm__ __volatile__("tas.b @%1\n\tmovt %0" : "=r"(t) : "r"(address) : "memory", "t");
    return t;
}

/* TRAPA #imm: SHC requires a constant; the one call site (nl_display) passes a literal and declares it int. */
DC_INLINE int _builtin_trapa(int number)
{
    __asm__ __volatile__("trapa %0" : : "i"(number) : "memory");
    return 0;
}

DC_INLINE void _builtin_prefetch(void *address)
{
    __asm__ __volatile__("pref @%0" : : "r"(address) : "memory");
}

DC_INLINE void _builtin_sleep(void)
{
    __asm__ __volatile__("sleep" : : : "memory");
}

DC_INLINE void _builtin_nop(void)
{
    __asm__ __volatile__("nop");
}

/* ---- scalar FPU: the exact instructions (no SH4ZAM approximations: results stay bit-identical) ---- */

DC_INLINE float _builtin_fabsf(float x)
{
    return __builtin_fabsf(x); /* FABS */
}

DC_INLINE float _builtin_sqrtf(float x)
{
    float r;
    __asm__("fsqrt %0" : "=f"(r) : "0"(x)); /* FSQRT, correctly rounded */
    return r;
}

/* FSCA FPUL,DRn: sine and cosine of angle / 65536 turns. SHC stores the sine first. */
DC_INLINE void _builtin_fsca(int angle, float *sine, float *cosine)
{
    register float s __asm__("fr2");
    register float c __asm__("fr3");
    __asm__("fsca fpul,dr2" : "=f"(s), "=f"(c) : "y"(angle));
    *sine = s;
    *cosine = c;
}

DC_INLINE float _builtin_fsrra(float x)
{
    float r;
    __asm__("fsrra %0" : "=f"(r) : "0"(x)); /* FSRRA, 1/sqrt approximation */
    return r;
}

/* ---- MAC unit (SHC's <umachine.h> sum-of-products helpers) ---- */

DC_INLINE int _builtin_macl(int *ptr1, int *ptr2, unsigned int count)
{
    int r = 0;
    while (count--)
        r += *ptr1++ * *ptr2++;
    return r;
}

DC_INLINE int _builtin_macw(short *ptr1, short *ptr2, unsigned int count)
{
    int r = 0;
    while (count--)
        r += *ptr1++ * *ptr2++;
    return r;
}

/* ---- string builtins: SHC expands them in place. A loop here, because the game's own strcpy is written with
   _builtin_strcpy. ---- */

DC_INLINE char *_builtin_strcpy(char *dst, const char *src)
{
    char *d = dst;
    while ((*d++ = *src++) != 0)
        ;
    return dst;
}

DC_INLINE int _builtin_strcmp(const char *left, const char *right)
{
    while (*left == *right && *left) {
        left++;
        right++;
    }
    return *(const unsigned char *)left - *(const unsigned char *)right;
}

/* ---- vector/matrix unit: SH4ZAM (dc/dc_sh4zam_glue.c) ---- */

/* FTRV XMTRX,FVn: out = XMTRX * in (shz_xmtrx_transform_vec4). */
void dc_shz_ftrv(const float *in, float *out);
/* XMTRX <- 16 floats / 16 floats <- XMTRX (shz_xmtrx_load/store_unaligned_4x4). */
void dc_shz_ld_ext(const float *matrix);
void dc_shz_st_ext(float *matrix);

/* FIPR FV4,FV8 with the vectors in element order, as SHC loads them (SH4ZAM's shz_dot8f either
   computes in C or permutes the elements, which can change the last bit of the hardware sum). */
DC_INLINE float _builtin_fipr(float *vec1, float *vec2)
{
    register float a0 __asm__("fr4") = vec1[0];
    register float a1 __asm__("fr5") = vec1[1];
    register float a2 __asm__("fr6") = vec1[2];
    register float a3 __asm__("fr7") = vec1[3];
    register float b0 __asm__("fr8") = vec2[0];
    register float b1 __asm__("fr9") = vec2[1];
    register float b2 __asm__("fr10") = vec2[2];
    register float b3 __asm__("fr11") = vec2[3];
    __asm__("fipr fv4,fv8"
            : "+f"(b3)
            : "f"(a0), "f"(a1), "f"(a2), "f"(a3), "f"(b0), "f"(b1), "f"(b2));
    return b3;
}

DC_INLINE void _builtin_ftrv(float *input, float *output)
{
    dc_shz_ftrv(input, output);
}

/* out = XMTRX * in + add / - sub, element by element (SHC: FTRV, then four FADD or FSUB). */
DC_INLINE void _builtin_ftrvadd(float *input, float *add, float *output)
{
    float v[4];
    dc_shz_ftrv(input, v);
    v[0] += add[0];
    v[1] += add[1];
    v[2] += add[2];
    v[3] += add[3];
    output[3] = v[3];
    output[2] = v[2];
    output[1] = v[1];
    output[0] = v[0];
}

DC_INLINE void _builtin_ftrvsub(float *input, float *sub, float *output)
{
    float v[4];
    dc_shz_ftrv(input, v);
    v[0] -= sub[0];
    v[1] -= sub[1];
    v[2] -= sub[2];
    v[3] -= sub[3];
    output[3] = v[3];
    output[2] = v[2];
    output[1] = v[1];
    output[0] = v[0];
}

/* Four vectors through XMTRX, one after the other: input and output may be the same matrix. */
DC_INLINE void _builtin_mtrx4mul(float (*input)[4], float (*output)[4])
{
    dc_shz_ftrv(input[0], output[0]);
    dc_shz_ftrv(input[1], output[1]);
    dc_shz_ftrv(input[2], output[2]);
    dc_shz_ftrv(input[3], output[3]);
}

DC_INLINE void _builtin_sub4(float *left, float *right, float *output)
{
    float x = left[0] - right[0], y = left[1] - right[1], z = left[2] - right[2],
          w = left[3] - right[3];
    output[3] = w;
    output[2] = z;
    output[1] = y;
    output[0] = x;
}

DC_INLINE void _builtin_add4(float *left, float *right, float *output)
{
    float x = left[0] + right[0], y = left[1] + right[1], z = left[2] + right[2],
          w = left[3] + right[3];
    output[3] = w;
    output[2] = z;
    output[1] = y;
    output[0] = x;
}

DC_INLINE void _builtin_ld_ext(float (*matrix)[4])
{
    dc_shz_ld_ext(&matrix[0][0]);
}

DC_INLINE void _builtin_st_ext(float (*matrix)[4])
{
    dc_shz_st_ext(&matrix[0][0]);
}

/* ---- products that are rounded before they are added ----
   SHC turns a * b + c into one FMAC and keeps a * b - c and c - a * b as two operations; -ffp-contract=on would fuse
   all three. tools/dc_gcc_prepare.py marks the products that must stay apart. */
#define __dc_unfused(product) __builtin_assoc_barrier(product)

/* Leaves two values in the first two float argument registers, as SHC's code happens to. opening_update calls
 * camera_apply_smoothed without its two rates, so the last task's leftovers decide how fast the opening's camera eases
 * (FIXUPS in tools/dc_gcc_prepare.py). Last in its function: nothing after it may work with floats. */
#define DC_LEAVE(first, second)                            \
    do {                                                   \
        float dc_first = (first), dc_second = (second);    \
        register float dc_fr4 __asm__("fr4") = dc_first;   \
        register float dc_fr5 __asm__("fr5") = dc_second;  \
        __asm__ volatile("" : : "f"(dc_fr4), "f"(dc_fr5)); \
    } while (0)
#define DC_LEAVE_FIRST(first)                           \
    do {                                                \
        register float dc_fr4 __asm__("fr4") = (first); \
        __asm__ volatile("" : : "f"(dc_fr4));           \
    } while (0)

/* ---- variadic functions ----
   The units carry their own <stdarg.h> (typedef char *va_list; va_start(ap, last) as
   "&last + sizeof(last), 4-aligned"), which relies on SHC's frame layout. Under gcc the named
   parameter may live in any spill slot, so tools/dc_gcc_prepare.py points every va_start
   (macro or already-expanded statement) here. With -mrenesas gcc passes the anonymous
   arguments on the stack exactly as SHC does, __builtin_va_list is a plain pointer to the
   first of them, and the units' own va_arg macros keep walking it 4 bytes at a time. */
#define __dc_va_start(ap, last)                    \
    ((void)((ap) = ({                              \
                __builtin_va_list __dc_va;         \
                __builtin_va_start(__dc_va, last); \
                (char *)__dc_va;                   \
            })))

#endif /* DC_MACHINE_H */
