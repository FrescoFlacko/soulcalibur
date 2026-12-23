/* @unit 8c0feb8c-8c0febdc @fill 00 @shc 5.1r08 -noextra */
extern float _in_coss(float);
extern volatile int _errno;

float cosf(float value)
{
    float result = _in_coss(value);
    if ((*(unsigned int *)&result & 0x7f800000) == 0x7f800000) {
        if (*(unsigned int *)&result & 0x7fffff)
            _errno = 1101;
        else
            _errno = 1100;
    }
    return result;
}
