/* @unit 8c102f3c-8c1030d0 @fill 00 @shc 5.1r08 -noextra */
/* Software floating-point mantissa helpers from the compiler runtime. */
extern void *memset(void *dst, int value, unsigned int size);
extern void *mem_copy_aligned(void *dst, const void *src, unsigned int size); /* memcpy */
extern int _lsft(unsigned char *value, int size);
extern int _rsft(unsigned char *value, int size);
extern int _sub(int borrow, unsigned char *a, unsigned char *b, int size);
extern void _add(unsigned char *a, unsigned char *b, int size);

/* manual: restoring division of big-endian mantissas with sticky-bit normalization. */
void _div64(short *exponent, unsigned char *mantissa, short other_exponent,
            unsigned char *dividend)
{
    unsigned char remainder[12];
    unsigned char divisor[12];
    unsigned char quotient[16];
    int i;
    unsigned char *bit;

    memset(remainder, 0, 4);
    mem_copy_aligned(remainder + 4, dividend, 8);
    memset(divisor, 0, 4);
    mem_copy_aligned(divisor + 4, mantissa, 8);
    memset(quotient, 0, 16);
    bit = quotient + 11;
    i = 66;
    while (i) {
        _lsft(quotient, 12);
        if (_sub(0, remainder, divisor, 12) >= 0)
            ++*bit;
        else
            _add(remainder, divisor, 12);
        _lsft(remainder, 12);
        i--;
    }
    i = 2;
    while (i) {
        _rsft(quotient, 16);
        i--;
    }
    if (remainder[0] ||
        remainder[1] ||
        remainder[2] ||
        remainder[3] ||
        remainder[4] ||
        remainder[5] ||
        remainder[6] ||
        remainder[7] ||
        remainder[8] ||
        remainder[9] ||
        remainder[10] ||
        remainder[11])
        quotient[12] |= 0x20;
    *exponent = other_exponent - *exponent;
    if (quotient[4] ||
        quotient[5] ||
        quotient[6] ||
        quotient[7] ||
        quotient[8] ||
        quotient[9] ||
        quotient[10] ||
        quotient[11] ||
        quotient[12]) {
        while (!(quotient[4] & 0x80)) {
            _lsft(quotient + 4, 9);
            --*exponent;
        }
    }
    mem_copy_aligned(mantissa, quotient + 4, 9);
}
