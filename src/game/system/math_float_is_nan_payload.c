/* @unit 8c04cdc0-8c04ce20 @fill NOP:00 -round=zero -speed */
/* 1 when the float is a NaN whose payload is not only the quiet bit. */
int math_float_is_nan_payload(float value)
{
    float copy;
    int i;
    float *place = &copy;
    *place = value;
    i = *(int *)place;
    return (i & 0x7f800000) == 0x7f800000 && (i & 0x3fffff);
}
