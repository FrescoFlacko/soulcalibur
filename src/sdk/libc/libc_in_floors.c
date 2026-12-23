/* @unit 8c1003dc-8c10043c @fill 00 @shc 5.1r08 -noextra -speed */
#define FLOAT_SIGN 0x80000000
#define FLOAT_EXPONENT 0x7f800000
#define WHOLE_EXPONENT 0x4f800000
typedef union {
    float value;
    int bits;
} FloatWord;
#define BITS(x) (*(int *)&(x))
extern const float _NIFONES;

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

float _in_floors(float x)
{
    float whole = truncated(x);

    if (BITS(x) & FLOAT_SIGN) {
        if (x != whole) {
            whole = _NIFONES + whole;
        }
    }
    return whole;
}
