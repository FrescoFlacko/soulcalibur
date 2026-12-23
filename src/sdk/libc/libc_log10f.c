/* @unit 8c0feccc-8c0fed1c @fill 00 @shc 5.1r08 -noextra */
extern float _in_log10s(float); /* _in_coss */
extern volatile int _errno;

float log10f(float value)
{
    float result = _in_log10s(value);
    if ((*(unsigned int *)&result & 0x7f800000) == 0x7f800000) {
        if (*(unsigned int *)&result & 0x7fffff)
            _errno = 1101;
        else
            _errno = 1100;
    }
    return result;
}
