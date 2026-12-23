/* @unit 8c1028ac-8c102b94 @fill 00 @shc 5.1r08 -noextra -fpu=mixed -nosize */
/* Runtime _log10 (SA2 sdk/runtime/_log10.c): the decimal exponent of a
 * double, as the whole part of its binary exponent times 0.301. Built like
 * SA2's runtime64 objects (-fpu=mixed, no -size). errno is volatile as the
 * SDK's errno.h declares it (runtime_cos_check.c binds the same word). */
extern volatile int _errno;
#define errno _errno
#define ENUM 1208
#define ERANGE 1100
int _duchek(long double value);
int _lsft(unsigned char *bytes, int n);
void _mvito4b(unsigned char *bytes, const unsigned long *word);
enum { DUCHEK_FINITE, DUCHEK_NAN, DUCHEK_INFINITE };
#define DOUBLE_TOP_HALF 3
#define DOUBLE_TOP_SIGN 0x8000
#define DOUBLE_TOP_FRACTION 0x000f
#define DOUBLE_TOP_FRACTION_BITS 4
#define DOUBLE_TOP_EXPONENT 0x7ff0
#define DOUBLE_FRACTION_BITS 52
#define DOUBLE_EXPONENT_MAX (DOUBLE_TOP_EXPONENT >> DOUBLE_TOP_FRACTION_BITS)
#define DOUBLE_BIAS 1023
/* the exponent field, shifted down, of a double from 0.5 up to 1 */
#define HALF_FIELD (DOUBLE_BIAS - 1)
/* the bit of a double's second byte from the top where its implicit 1 would
 * lie */
#define IMPLICIT_BIT 0x10
/* the bits of a word, half a double */
#define WORD_BITS 32
/* log10 2, to three places */
#define LOG10_TWO 0.301L
double runtime_log10_split_exponent(long double value, int *exp);
double runtime_log10_split_whole(long double value, long double *whole);

int _log10(long double value)
{
    int exp;
    long double whole;

    runtime_log10_split_exponent(value, &exp);
    runtime_log10_split_whole(exp * LOG10_TWO, &whole);
    return (int)whole;
}

/* frexp for a double. store value's binary exponent in *exp, and return its
 * fraction. a nonzero fraction's magnitude lies in [0.5, 1). a zero returns
 * 0, with *exp 0. a NaN sets errno to ENUM and an infinity sets it to ERANGE.
 * either returns all ones and leaves *exp unset */
double runtime_log10_split_exponent(long double value, int *exp)
{
    unsigned char bytes[8];
    unsigned int keep = DOUBLE_TOP_SIGN | DOUBLE_TOP_FRACTION;
    unsigned char *at;
    int kind;
    int top;

    if ((kind = _duchek(value))) {
        if (kind == DUCHEK_NAN) {
            errno = ENUM;
        }
        if (kind == DUCHEK_INFINITE) {
            errno = ERANGE;
        }

        ((unsigned long *)&value)[0] = -1;
        ((unsigned long *)&value)[1] = -1;
        return value;
    }
    if (value == 0.0) {
        *exp = 0;
        return 0.0;
    }
    at = (unsigned char *)&value;

    top = *((unsigned short *)at + DOUBLE_TOP_HALF);
    *exp = (((unsigned int)top >> DOUBLE_TOP_FRACTION_BITS) &
            DOUBLE_EXPONENT_MAX) -
           HALF_FIELD;
    if (!(*exp + HALF_FIELD)) {
        /* a subnormal. shift its fraction left until the leading 1 stands at
         * the implicit bit */
        ++*exp;

        *((unsigned short *)at + DOUBLE_TOP_HALF) &= keep;

        _mvito4b(bytes, (unsigned long *)at + 1);
        _mvito4b(bytes + 4, (unsigned long *)at);
        while (!(bytes[1] & IMPLICIT_BIT)) {
            _lsft(bytes + 1, 7);
            --*exp;
        }

        _mvito4b(at + 4, (unsigned long *)bytes);
        _mvito4b(at, (unsigned long *)bytes + 1);
    }

    kind = HALF_FIELD << DOUBLE_TOP_FRACTION_BITS;

    *((unsigned short *)at + DOUBLE_TOP_HALF) &= keep;
    *((unsigned short *)at + DOUBLE_TOP_HALF) |= kind;
    return value;
}

/* modf for a double, as far as _log10 needs it. *whole gets 0 where value's
 * magnitude is below 1, and value itself otherwise, for _log10 to truncate.
 * the double returned isn't modf's fraction, and _log10 doesn't read it. a
 * NaN sets errno to ENUM and an infinity sets it to ERANGE. either returns all
 * ones and leaves *whole unset */
double runtime_log10_split_whole(long double value, long double *whole)
{
    int kind;
    int exp;
    unsigned long mask;

    if ((kind = _duchek(value))) {
        if (kind == DUCHEK_NAN) {
            errno = ENUM;
        }
        if (kind == DUCHEK_INFINITE) {
            errno = ERANGE;
        }

        ((unsigned long *)&value)[0] = -1;
        ((unsigned long *)&value)[1] = -1;
        return value;
    }

    exp = ((unsigned short *)((unsigned char *)&value +
                              (DOUBLE_TOP_HALF * sizeof(unsigned short))))[0];
    exp =
        ((unsigned int)exp >> DOUBLE_TOP_FRACTION_BITS & DOUBLE_EXPONENT_MAX) -
        DOUBLE_BIAS;
    if (exp < 0) {
        *whole = 0.0;
    } else {
        *whole = value;
        if (exp < DOUBLE_FRACTION_BITS) {

            if ((DOUBLE_FRACTION_BITS - exp) / WORD_BITS > 0) {
                ((unsigned long *)&value)[0] = 0;
            }
            /* for an exponent from 21 to 51, every fraction bit left to clear
             * lies in the low word. this clears as many low bits of the high
             * word instead. only the double returned changes, and _log10
             * doesn't read it */
            mask = -1UL << ((DOUBLE_FRACTION_BITS - exp) % WORD_BITS);
            ((unsigned long *)&value)[1] &= mask;
        }
    }
    value -= *whole;
    if (*whole < 0.0) {
        ((unsigned char *)&value)[7] |= DOUBLE_TOP_SIGN >> 8;
    }
    return value;
}
