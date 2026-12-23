/* @unit 8c101518-8c101538 @fill 00 @shc 5.1r08 -noextra */
extern const float app_cos_coefficients[];

/* manual: Horner evaluation of the cosine polynomial in the squared argument. */
float _app_coss(float x)
{
    const float *coefficient = app_cos_coefficients;
    float square = x * x;
    int count;

    x = *coefficient++;
    count = 6;
    do
        x = x * square + *coefficient++;
    while (--count > 0);
    return x;
}
