/* @unit 8c1008e0-8c1009e0 @fill 00 @shc 5.1r08 -noextra -speed */
#define FLOAT_SIGN 0x80000000
#define FLOAT_EXPONENT 0x7f800000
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
extern const float _QUOPAIS;
extern const float _NQUOPAIS;
extern float _in_fmods(float x, float y, unsigned int *quotient);
extern float _app_coss(float x);
extern float _app_sins(float x);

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

float _in_sins(float x)
{
    float result;
    unsigned int octant;
    int negative;
    int kind = classify(x);

    if (kind & (CLASS_NAN | CLASS_INFINITE)) {
        return _IFNANS;
    }
    if (kind & CLASS_NEGATIVE) {
        x = -x;
        negative = 1;
    } else {
        negative = 0;
    }
    x = _in_fmods(x, _QUOPAIS, &octant);
    octant &= 7;
    if (octant & 1) {
        x = _NQUOPAIS + x;
    }
    switch (octant) {
    case 0:
    case 7:
        result = _app_sins(x);
        break;
    case 1:
    case 2:
        result = _app_coss(x);
        break;
    case 3:
    case 4:
        x = _app_sins(x);
        result = -x;
        break;
    case 5:
    case 6:
        x = _app_coss(x);
        result = -x;
        break;
    }
    if (negative) {
        result = -result;
    }
    return result;
}
