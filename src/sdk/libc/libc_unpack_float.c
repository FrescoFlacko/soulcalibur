/* @unit 8c102d08-8c102e10 @fill 00 @shc 5.1r08 -noextra -fpu=mixed */
/* Runtime double unpack: sign, biased exponent and a normalized 7-byte
 * big-endian mantissa. -fpu=mixed gives the FPSCR PR/SZ clears before calls. */
extern void _mvito4b(unsigned char *bytes, const unsigned long *word);
extern void *mem_copy_aligned(void *dst, const void *src, unsigned int n); /* memcpy */
extern int _lsfts(unsigned char *bytes, int n, short bits);

void _unpack(long double value, signed char *sign, short *exponent,
             unsigned char *fraction)
{
    unsigned short *top;
    unsigned char word[4];

    /* the double's halfwords and words read in place, at value's own address */
    top = (unsigned short *)&value + 3;
    /* the masked sign compared with 0x8000 and the exponent masked after it is
     * stored: both spellings keep the original's loads */
    *sign = (*top & 0x8000) == 0x8000 ? -1 : 1;
    *exponent = *top;
    *exponent = (*exponent & 0x7ff0) >> 4;
    _mvito4b(word, (const unsigned long *)(top - 1));
    mem_copy_aligned(fraction, word + 1, 3);
    _mvito4b(word, (const unsigned long *)(top - 3));
    mem_copy_aligned(fraction + 3, word, 4);
    /* fraction holds the exponent's low 4 bits, then the 52 fraction bits;
     * shifting it left by 3 leaves one bit above them for the leading 1 */
    _lsfts(fraction, 7, 3);
    if (*exponent > 0) {
        fraction[0] |= 0x80;
    } else {
        ++*exponent;
        fraction[0] &= 0x7f;
        while (!(fraction[0] & 0x80)) {
            _lsfts(fraction, 7, 1);
            --*exponent;
        }
    }
}
