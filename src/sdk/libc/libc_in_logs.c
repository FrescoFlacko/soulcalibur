/* @unit 8c100648-8c100774 @fill 00 @shc 5.1r08 -noextra -speed */
#define FLOAT_SIGN 0x80000000
#define FLOAT_EXPONENT 0x7f800000
#define FLOAT_FRACTION 0x007fffff
enum {
    CLASS_NAN = 1,
    CLASS_INFINITE = 2,
    CLASS_ZERO = 4,
    CLASS_NEGATIVE = 8
};
typedef union {
    float value;
    int bits;
} FloatWord;
extern const float _IFNANS;
extern const float _IFINFS;
extern const float _NIFINFS;
extern const float _IFONES;
extern const float _IFZEROS;
extern const float _LOGE2S;
extern const float _HALFS;
extern const float k_logf_sqrt2;
extern const float k_logf_minus_sqrt2;
extern const float k_logf_series_coeffs[];
#define BITS(x) (*(int *)&(x))

#pragma inline(classify)
static int classify(float x)
{
    int kind = 0;
    FloatWord word;

    word.value = x;
    if (word.bits < 0) {
        kind = CLASS_NEGATIVE;
    }
    if (x == 0.0F) {
        kind |= CLASS_ZERO;
    } else if ((word.bits & ~FLOAT_SIGN) == FLOAT_EXPONENT) {
        kind |= CLASS_INFINITE;
    } else if (x != x) {
        kind |= CLASS_NAN;
    }
    return kind;
}

#pragma inline(polynomial)
static float polynomial(float x, const float *coefficient, int count)
{
    float sum = *coefficient++;

    do
        sum = sum * x + *coefficient++;
    while (--count > 0);
    return sum;
}

float _in_logs(float x)
{
    float mantissa;
    float ratio;
    float scale;
    float sum;
    float y;
    int kind;

    kind = classify(x);
    if (kind & CLASS_NAN) {
        return _IFNANS;
    } else if (kind & CLASS_ZERO) {
        return _NIFINFS;
    } else if (kind & CLASS_NEGATIVE) {
        return _IFNANS;
    } else if (kind & CLASS_INFINITE) {
        return _IFINFS;
    } else if (x == _IFONES) {
        return _IFZEROS;
    }
    mantissa = x;
    BITS(mantissa) &= FLOAT_SIGN | FLOAT_FRACTION;
    BITS(mantissa) |= 0x3f800000;
    scale = ((float)(((BITS(x) & FLOAT_EXPONENT) >> 23) - 127) + _HALFS) * _LOGE2S;
    ratio = (k_logf_minus_sqrt2 + mantissa) / (k_logf_sqrt2 + mantissa);
    y = ratio * polynomial(ratio * ratio, k_logf_series_coeffs, 7);
    return scale + y;
}
