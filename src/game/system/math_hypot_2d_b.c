/* @unit 8c060de4-8c060df0 -extra=a=800 -size */
/* Length of a 2D vector; a second copy. */
float math_hypot_2d_b(float x, float y)
{
    y *= y;
    x *= x;
    y += x;
    y = _builtin_sqrtf(y);
    return y;
}
