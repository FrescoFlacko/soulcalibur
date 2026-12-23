/* @unit 8c1031e8-8c10333c @fill 00 @shc 5.1r08 -noextra */
extern void _pow10(int n, short *exponent, unsigned char *fraction);
extern void _mult64(short *a_exponent, unsigned char *a, short b_exponent,
             const unsigned char *b);
extern int _rnd(unsigned char *bytes, int bits);
typedef unsigned long size_t;
extern void *mem_copy_aligned(void *s1, const void *s2, size_t n); /* memcpy */
extern void *memset(void *s, int c, size_t n);
extern const unsigned char k_power_ten_mantissas[2][8][8]; /* runtime_power_mantissas */
extern const short k_power_ten_exponents[2][8]; /* runtime_power_exponents */
void _power(int n, short *exponent, unsigned char *fraction);

void _power(int n, short *exponent, unsigned char *fraction)
{
    int negative;
    int whole;
    int rest;
    int i;
    short scale;
    unsigned char product[9];
    unsigned char unused[12];
    if (n >= 0) {
        negative = 0;
    } else {
        negative = 1;
        n = -n;
    }
    whole = n / 27;
    rest = n % 27;
    if (negative == 1 && rest != 0) {
        rest = 27 - rest;
        scale = k_power_ten_exponents[1][0];
        mem_copy_aligned(product, k_power_ten_mantissas[1][0], 8);
        product[8] = 0;
    } else {
        memset(product, 0, 9);
        product[0] |= 0x80;
        scale = 0;
    }
    for (i = 0; i < 8; i++) {
        if (whole & 1) {
            _mult64(&scale, product, k_power_ten_exponents[negative][i],
                    k_power_ten_mantissas[negative][i]);
            if (_rnd(product, 64)) {
                scale++;
                product[0] |= 0x80;
            }
        }
        whole >>= 1;
    }
    if (rest != 0) {
        _pow10(rest, exponent, fraction);
        _mult64(&scale, product, *exponent, fraction);
        if (_rnd(product, 64) == 1) {
            scale++;
            product[0] |= 0x80;
        }
    }
    *exponent = scale;
    mem_copy_aligned(fraction, product, 8);
}
