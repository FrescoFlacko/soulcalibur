/* @unit 8c10315c-8c1031cc @fill 00 @shc 5.1r08 -noextra */
extern void _mult(unsigned char *left, const unsigned char *right, unsigned char *product);
extern int _lsft(unsigned char *mantissa, int length);
extern void _setsbit(unsigned char *mantissa, int length, int position);
extern void *mem_copy_aligned(void *destination, const void *source,
                              unsigned int length); /* memcpy */

/* manual: multiply mantissas, normalize and round the product, then copy it back. */
int _mult64(short *exponent, unsigned char *left, int right_exponent, const unsigned char *right)
{
    unsigned char storage[16];
    unsigned char *result;
    short *ep = exponent;

    right_exponent += *ep;
    *ep = right_exponent;
    result = storage;
    _mult(left, right, result);
    if (result[0] & 128)
        ++*ep;
    else
        _lsft(result, 16);
    _setsbit(result, 16, 66);
    result[8] &= 224;
    return (int)mem_copy_aligned(left, result, 9);
}
