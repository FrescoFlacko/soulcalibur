/* @unit 8c10173c-8c101840 @fill 00 @shc 5.1r08 -noextra */
#define FLOAT_SIGN 0x80000000
#define FLOAT_EXPONENT 0x7f800000
#define FLOAT_FRACTION 0x007fffff
#define WHOLE_EXPONENT 0x4f800000
extern const float _IFNANS;
#pragma inline(truncated)

static float truncated(float x)
{
    union {
        float value;
        int bits;
    } word;
    int sign;

    word.value = x;
    sign = word.bits & FLOAT_SIGN;
    if ((word.bits & FLOAT_EXPONENT) < WHOLE_EXPONENT) {
        word.value = (float)(int)x;
    }
    word.bits |= sign;
    return word.value;
}

float _in_fmods(float x, float y, unsigned int *quotient)
{
    union {
        float value;
        int bits;
    } dividend, divisor, remainder;
    float whole_quotient;
    int sign;

    dividend.value = x;
    divisor.value = y;
    if ((dividend.bits & FLOAT_EXPONENT) == FLOAT_EXPONENT ||
        ((divisor.bits & FLOAT_EXPONENT) == FLOAT_EXPONENT &&
         (divisor.bits & FLOAT_FRACTION) != 0) ||
        divisor.value == 0.0F) {
        *quotient = 0;
        remainder.value = _IFNANS;
    } else if ((divisor.bits & FLOAT_EXPONENT) == FLOAT_EXPONENT) {
        *quotient = 0;
        remainder.value = x;
    } else {
        sign = dividend.bits & FLOAT_SIGN;
        dividend.bits &= ~FLOAT_SIGN;
        divisor.bits &= ~FLOAT_SIGN;
        whole_quotient = truncated(dividend.value / divisor.value);
        *quotient = (unsigned int)whole_quotient;
        remainder.value = dividend.value - ((float)*quotient * divisor.value);
        remainder.bits |= sign;
    }
    return remainder.value;
}
