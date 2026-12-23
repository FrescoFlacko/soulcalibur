/* @unit 8c0fed84-8c0fede0 @fill 00 @shc 5.1r08 -noextra -speed */
#define BITS(x) (*(int *)&(x))
extern float _in_modfs(float x, float *whole);
extern volatile int _errno;

float modff(float x, float *whole)
{
    float part;
    float result;

    result = _in_modfs(x, &part);
    *whole = part;
    if ((BITS(result) & 0x7f800000) == 0x7f800000) {
        if (BITS(result) & 0x7fffff)
            _errno = 1101;
        else
            _errno = 1100;
    }
    return result;
}
