/* @unit 8c101840-8c1019b8 @fill 00 @shc 5.1r08 -noextra -speed */
#define FLOAT_SIGN 0x80000000
#define FLOAT_EXPONENT 0x7f800000
#define WHOLE_EXPONENT 0x4f800000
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
extern const float _IFONES;
extern const float _NIFONES;
extern const float _IFZEROS;
extern const float _LOGE2S;
extern const float k_expf_numerator_coeffs[];
extern const float k_expf_denominator_coeffs[];
extern const float k_expf_log2_e;
extern float _in_ldexps(float x, int n);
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
#pragma inline(truncated)

static float truncated(float x)
{
    FloatWord word;
    int sign;

    word.value = x;
    sign = word.bits & FLOAT_SIGN;
    if ((word.bits & FLOAT_EXPONENT) < WHOLE_EXPONENT) {
        word.value = (float)(int)x;
    }
    word.bits |= sign;
    return word.value;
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

float _in_exps(float x)
{
    float fraction;
    float whole;
    float scaled;
    float y;
    float top;
    int power;
    int kind;

    kind = classify(x);
    if (kind & CLASS_NAN) {
        return _IFNANS;
    } else if (kind & CLASS_ZERO) {
        return _IFONES;
    }
    if (((BITS(x) & FLOAT_EXPONENT) >> 23) - 127 >= 15) {
        if (kind & CLASS_NEGATIVE) {
            return _IFZEROS;
        } else
            return _IFINFS;
    }
    scaled = +x * k_expf_log2_e;
    whole = truncated(scaled);
    fraction = scaled - whole;
    power = (int)whole;
    if (((BITS(fraction) & FLOAT_EXPONENT) >> 23) - 127 >= -1) {
        if (BITS(fraction) & FLOAT_SIGN) {
            fraction = _IFONES + fraction;
            power--;
        } else {
            fraction = _NIFONES + fraction;
            power++;
        }
    }
    y = fraction * _LOGE2S;
    top = polynomial(y, k_expf_numerator_coeffs, 6);
    top = top / polynomial(y, k_expf_denominator_coeffs, 6);
    return _in_ldexps(top, power);
}
