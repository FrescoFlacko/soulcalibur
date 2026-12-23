/* @unit 8c10155c-8c10173c @data 8c1384d0-8c1384e8 @fill 00 -noextra -speed */
#define FLOAT_SIGN 0x80000000
#define FLOAT_EXPONENT 0x7f800000
#define FLOAT_FRACTION_BITS 23
#define FLOAT_BIAS 127
enum { CLASS_NAN = 1, CLASS_INFINITE = 2, CLASS_ZERO = 4, CLASS_NEGATIVE = 8 };
extern const float _IFNANS;
extern const float _IFONES;
extern const float _NIFONES;
extern const float _IFZEROS;
extern const float _HLFPAIS;
extern const float _QUOPAIS;
extern const float _NQUOTS;
extern const float _NHALFS;
extern float _in_fmods(float x, float y, unsigned int *quotient);
#pragma inline(classify)

static int classify(float x)
{
    int kind = 0;
    union {
        float value;
        int bits;
    } word;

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
extern float _in_ldexps(float x, int n);
extern float _app_atans(float x);
#define HUGE_EXPONENT 32
#define QUARTER_EXPONENT (-2)
#define HALF_EXPONENT (-1)

float _in_atans(float x)
{
    float offset;
    float reduced;
    float result;
    float magnitude;
    unsigned int eighth;
    unsigned int kind;

    static const float atan_quarter = 0.24497867F;
    static const float atan_half = 0.4636476F;
    static const float atan_three_quarters = 0.6435011F;
    static const float three_quarters = 0.75F;
    static const float minus_three_quarters = -0.75F;
    static const float an_eighth = 0.125F;

    kind = classify(x);
    magnitude = x;
    if (*(int *)&magnitude & FLOAT_SIGN) {
        magnitude = -magnitude;
    }
    if (kind & CLASS_NAN) {
        result = _IFNANS;
    } else if ((((*(int *)&magnitude & FLOAT_EXPONENT) >> FLOAT_FRACTION_BITS) -
                FLOAT_BIAS) >= HUGE_EXPONENT) {
        result = _HLFPAIS;
        if (kind & CLASS_NEGATIVE) {
            result = -result;
        }
    } else if (kind & CLASS_ZERO) {
        result = x;
    } else {
        if (magnitude < _IFONES) {
            offset = _IFZEROS;
            reduced = magnitude;
        } else if (_IFONES == magnitude) {
            result = _QUOPAIS;
            if (kind & CLASS_NEGATIVE) {
                result = -result;
            }
            return result;
        } else {
            offset = _QUOPAIS;
            reduced = (_NIFONES + magnitude) / (_IFONES + magnitude);
        }
        _in_fmods(reduced, an_eighth, &eighth);
        switch (eighth) {
        case 0:
            result = offset + _app_atans(reduced);
            break;
        case 1:
        case 2:
            result =
                offset + atan_quarter +
                _app_atans((_NQUOTS + reduced) /
                           (_IFONES + _in_ldexps(reduced, QUARTER_EXPONENT)));
            break;
        case 3:
        case 4:
            result = offset + atan_half +
                     _app_atans((_NHALFS + reduced) /
                                (_IFONES + _in_ldexps(reduced, HALF_EXPONENT)));
            break;
        case 5:
        case 6:
            result = offset + atan_three_quarters +
                     _app_atans((reduced + minus_three_quarters) /
                                ((three_quarters * reduced) + _IFONES));
            break;
        case 7:
            result = offset + _QUOPAIS +
                     _app_atans((_NIFONES + reduced) / (_IFONES + reduced));
            break;
        }
        if (kind & CLASS_NEGATIVE) {
            result = -result;
        }
    }
    return result;
}
