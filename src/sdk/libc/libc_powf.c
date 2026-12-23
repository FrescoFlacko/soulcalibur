/* @unit 8c0fee30-8c0fee80 @fill 00 @shc 5.1r08 -noextra */
extern float _in_pows(float);
extern volatile int _errno;

float powf(float value)
{
    float result = _in_pows(value);
    if ((*(unsigned int *)&result & 0x7f800000) == 0x7f800000) {
        if (*(unsigned int *)&result & 0x7fffff)
            _errno = 1101;
        else
            _errno = 1100;
    }
    return result;
}
