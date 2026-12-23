/* @unit 8c10043c-8c1004fc @fill 00 @shc 5.1r08 -noextra -speed */
#define FLOAT_SIGN 0x80000000
#define FLOAT_EXPONENT 0x7f800000
#define FLOAT_FRACTION 0x007fffff
typedef union {
    float value;
    int bits;
} FloatWord;
extern const float _IFNANS;
extern const float _IFINFS;
extern const float _NIFINFS;
extern const float _IFZEROS;
extern const float _NIFZEROS;

float _in_ldexps(float x, int n)
{
    FloatWord word;
    int exponent;

    word.value = x;
    exponent = word.bits & FLOAT_EXPONENT;
    if (exponent == FLOAT_EXPONENT) {
        if ((word.bits & FLOAT_FRACTION) == 0) {
            if ((word.bits & FLOAT_SIGN) == 0) {
                return _IFINFS;
            }
            return _NIFINFS;
        }
        return _IFNANS;
    }
    if (exponent <= 0) {
        if ((word.bits & FLOAT_SIGN) == 0) {
            return _IFZEROS;
        }
        return _NIFZEROS;
    }
    exponent = (exponent >> 23) + n;
    if (exponent <= 0 || exponent >= 255) {
        if (n >= 0) {
            if ((word.bits & FLOAT_SIGN) == 0) {
                return _IFINFS;
            }
            return _NIFINFS;
        }
        if ((word.bits & FLOAT_SIGN) == 0) {
            return _IFZEROS;
        }
        return _NIFZEROS;
    }
    word.bits = (word.bits & FLOAT_SIGN) | (exponent << 23) | (word.bits & FLOAT_FRACTION);
    return word.value;
}
