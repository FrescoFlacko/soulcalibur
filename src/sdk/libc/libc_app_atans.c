/* @unit 8c1022fc-8c102320 @fill 00 @shc 5.1r08 -noextra -speed */
extern const float k_atanf_series_coeffs[];

#pragma inline(polynomial)
static float polynomial(float x, const float *coefficient, int count)
{
    float sum = *coefficient++;

    do
        sum = sum * x + *coefficient++;
    while (--count > 0);
    return sum;
}

float _app_atans(float x)
{
    return x * polynomial(x * x, k_atanf_series_coeffs, 5);
}
