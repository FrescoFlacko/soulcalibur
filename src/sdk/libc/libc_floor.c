/* @unit 8c0febdc-8c0fec2c @fill 00 @shc 5.1r08 -noextra */
extern float _in_floors(float);
extern volatile int _errno;

float libc_floor(float value)
{
    float result = _in_floors(value);
    if ((*(unsigned int *)&result & 0x7f800000) == 0x7f800000) {
        if (*(unsigned int *)&result & 0x7fffff)
            _errno = 1101;
        else
            _errno = 1100;
    }
    return result;
}
