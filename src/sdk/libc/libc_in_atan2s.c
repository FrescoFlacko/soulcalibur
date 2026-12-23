/* @unit 8c100384-8c1003dc @fill 00 @shc 5.1r08 -noextra -speed */
#define FLOAT_SIGN 0x80000000
#define BITS(x) (*(int *)&(x))
extern const float _PAIS;
extern const float _NPAIS;
extern float _in_atans(float x);

float _in_atan2s(float y, float x)
{
    float angle = _in_atans(y / x);

    if (BITS(x) & FLOAT_SIGN) {
        if (BITS(y) & FLOAT_SIGN) {
            angle = _NPAIS + angle;
        } else {
            angle = _PAIS + angle;
        }
    }
    return angle;
}
