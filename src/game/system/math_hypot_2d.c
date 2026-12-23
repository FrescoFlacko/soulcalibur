/* @unit 8c060fbc-8c060fc8 -extra=a=800 -size */
float math_hypot_2d(float x, float y)
{
    y *= y;
    x *= x;
    return _builtin_sqrtf(x + y);
}
