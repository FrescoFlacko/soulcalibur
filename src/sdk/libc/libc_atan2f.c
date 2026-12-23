/* @unit 8c0feb30-8c0feb80 @fill 00 @shc 5.1r08 -noextra */
extern float _in_atan2s(float);
extern volatile int _errno;

float atan2f(float value)
{
    float result = _in_atan2s(value);
    if ((*(unsigned int *)&result & 0x7f800000) == 0x7f800000) {
        if (*(unsigned int *)&result & 0x7fffff)
            _errno = 1101;
        else
            _errno = 1100;
    }
    return result;
}
