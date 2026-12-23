/*
 * dc/dc_sh4zam_glue.c - the SHC vector/matrix intrinsics on top of SH4ZAM.
 *
 * dc/dc_machine.h maps _builtin_ftrv, _builtin_ld_ext and _builtin_st_ext (SHC's <umachine.h>
 * FTRV/XMTRX builtins) to the three functions below (_builtin_fipr is inline asm there). They are
 * out of line because SH4ZAM's headers need C11 + GNU extensions while every game unit is gnu89.
 *
 * SH4ZAM (https://github.com/gyrovorbis/sh4zam, pinned in dc/Makefile) is compiled here with its own
 * SH4 back-end (SHZ_BACKEND=SHZ_SH4: the FIPR/FTRV/paired-FMOV inline asm) and without thread-local
 * storage (SHZ_TLS_DISABLED: the SH TLS model would claim GBR, which the game's renderer sets itself).
 *
 * ABI: this file and libsh4zam.a use gcc's default SH calling convention (as KallistiOS does), the
 * game units use -mrenesas (SHC's). For these three signatures - pointers in R4/R5, a float in FR0 or
 * nothing back, no varargs, no structures - both conventions are the same registers.
 *
 * XMTRX is the real SH-4 back bank: the retained asm renderer, the inline_asm helpers
 * (tools/dc_gcc_prepare.py) and these functions all see one matrix, as in the retail build.
 */
#include <sh4zam/shz_sh4zam.h>

#if SHZ_BACKEND != SHZ_SH4
#error "dc/dc_sh4zam_glue.c needs SH4ZAM's SH4 back-end (-m4-single-only, SHZ_BACKEND=SHZ_SH4)"
#endif

void dc_shz_ftrv(const float *in, float *out);
void dc_shz_ld_ext(const float *matrix);
void dc_shz_st_ext(float *matrix);

/* FTRV XMTRX,FVn: out = XMTRX * in (in and out may alias, as with SHC's ftrv(vec, vec)). */
void dc_shz_ftrv(const float *in, float *out)
{
    shz_vec4_t v = shz_xmtrx_transform_vec4(shz_vec4_init(in[0], in[1], in[2], in[3]));

    out[0] = v.x;
    out[1] = v.y;
    out[2] = v.z;
    out[3] = v.w;
}

/* XF0..XF15 <- matrix[0..15] (SHC ld_ext: FMOV.S @Rm+ into the back bank, in memory order).
   The game's matrices are 4-byte aligned; SH4ZAM picks paired FMOV only for 8-byte aligned ones. */
void dc_shz_ld_ext(const float *matrix)
{
    shz_xmtrx_load_unaligned_4x4(matrix);
}

/* matrix[0..15] <- XF0..XF15 (SHC st_ext). */
void dc_shz_st_ext(float *matrix)
{
    shz_xmtrx_store_unaligned_4x4(matrix);
}
