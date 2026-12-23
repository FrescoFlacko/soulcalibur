/* @unit 8c0fec7c-8c0feccc @fill 00 @shc 5.1r08 -noextra */
extern float _in_ldexps(float);
extern volatile int _errno;

float ldexpf(float value)
{
    float result = _in_ldexps(value);
    if ((*(unsigned int *)&result & 0x7f800000) == 0x7f800000) {
        if (*(unsigned int *)&result & 0x7fffff)
            _errno = 1101;
        else
            _errno = 1100;
    }
    return result;
}
