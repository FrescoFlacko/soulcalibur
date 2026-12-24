/* @unit 8c1009e0-8c100bf8 @data 8c138340-8c138364 @fill 00 -noextra -speed */
#define FLOAT_SIGN 0x80000000
#define FLOAT_EXPONENT 0x7f800000
#define FLOAT_FRACTION_BITS 23
#define FLOAT_BIAS 127
enum {
    CLASS_NAN = 1,
    CLASS_INFINITE = 2,
    CLASS_ZERO = 4,
    CLASS_NEGATIVE = 8
};
extern const float _IFNANS;
extern const float _IFONES;
extern const float _IFZEROS;
extern const float _NIFZEROS;
extern const float _QUOPAIS;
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

#pragma inline(polynomial)

static float polynomial(float x, const float *coefficient, int degree)
{
    float sum = *coefficient++;

    do {
        sum = (sum * x) + *coefficient++;
    } while (--degree > 0);
    return sum;
}

/* tan x from the remainder of |x| by pi/4: a quotient of two polynomials in
   the remainder's square, highest power first. */
float _in_tans(float x)
{
    static const float sine_terms[] = {-36.206127F, 6942.333F, -270371.7F, 2027025.0F};
    static const float cosine_terms[] = {1.0098523F, -632.05743F, 52021.23F, -946046.7F,
                                         2027025.0F};
    float result;
    unsigned int octant;
    float reduced;
    int kind = classify(x);
    int negative;

    if (kind & (CLASS_NAN | CLASS_INFINITE)) {
        return _IFNANS;
    } else if (kind & CLASS_NEGATIVE) {
        x = -x;
        negative = 1;
    } else {
        negative = 0;
    }
    reduced = _in_fmods(x, _QUOPAIS, &octant);
    octant &= 3;
    if ((((*(int *)&reduced & FLOAT_EXPONENT) >> FLOAT_FRACTION_BITS) - FLOAT_BIAS) <=
        -FLOAT_BIAS) {
        switch (octant) {
        case 0:
            result = _IFZEROS;
            break;
        case 1:
            result = _IFONES;
            break;
        case 2:
            result = _IFNANS;
            break;
        case 3:
            result = _NIFZEROS;
            break;
        }
    } else {
        switch (octant) {
        case 0:
            result = polynomial(reduced * reduced, sine_terms, 3) * reduced /
                     polynomial(reduced * reduced, cosine_terms, 4);
            break;
        case 1:
            reduced = _QUOPAIS - reduced;
            result = polynomial(reduced * reduced, cosine_terms, 4) /
                     (polynomial(reduced * reduced, sine_terms, 3) * reduced);
            break;
        case 2:
            result = polynomial(reduced * reduced, cosine_terms, 4) /
                     (polynomial(reduced * reduced, sine_terms, 3) * reduced);
            negative++;
            break;
        case 3:
            reduced = _QUOPAIS - reduced;
            result = polynomial(reduced * reduced, sine_terms, 3) * reduced /
                     polynomial(reduced * reduced, cosine_terms, 4);
            negative++;
            break;
        }
    }
    if (negative & 1) {
        result = -result;
    }
    return result;
}
