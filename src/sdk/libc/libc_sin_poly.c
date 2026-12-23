/* @unit 8c101538-8c10155c @fill 00 @shc 5.1r08 -noextra */
extern const float app_sin_coefficients[];

/* Horner evaluation of the sine polynomial in the squared argument. */
float _app_sins(float x)
{
    const float *coefficient = app_sin_coefficients;
    float polynomial;
    float square = x * x;
    register int count;
    polynomial = *coefficient++;
    count = 6;
    do {
        polynomial = square * polynomial + *coefficient++;
        if (--count <= 0) {
            square = polynomial;
            break;
        }
    } while (1);
    return x * square;
}
