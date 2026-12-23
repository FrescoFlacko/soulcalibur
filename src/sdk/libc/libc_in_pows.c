/* @unit 8c100774-8c1008e0 @fill 00 @shc 5.1r08 -noextra -speed */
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
extern const float _IFONES;
extern const float _IFZEROS;
extern float _in_logs(float x);
extern float _in_exps(float x);
extern float _in_ldexps(float x, int n);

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

float _in_pows(float x, float y)
{
    float half;
    int x_kind;
    int y_kind;

    x_kind = classify(x);
    y_kind = classify(y);
    if ((x_kind | y_kind) & CLASS_NAN) {
        return _IFNANS;
    } else if (x_kind & CLASS_ZERO) {
        if (y_kind & (CLASS_ZERO | CLASS_NEGATIVE)) {
            return _IFNANS;
        } else {
            return _IFZEROS;
        }
    }
    if (y_kind & CLASS_ZERO) {
        return _IFONES;
    }
    if (x_kind & CLASS_NEGATIVE) {
        if (y == truncated(y) && !(y_kind & CLASS_INFINITE)) {
            x = -x;
            x = _in_exps(_in_logs(x) * y);
            half = _in_ldexps(y, -1);
            if (half != truncated(half)) {
                x = -x;
            }
            return x;
        } else {
            return _IFNANS;
        }
    } else {
        return _in_exps(_in_logs(x) * y);
    }
}
