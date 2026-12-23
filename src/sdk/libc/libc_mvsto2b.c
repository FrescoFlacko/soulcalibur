/* @unit 8c1036c0-8c1036e0 @fill 00 @shc 5.1r08 -noextra -cpu=sh3 */
/* Reload the native value for each big-endian byte, preserving buffer aliasing. */
void _mvsto2b(unsigned char *out, const unsigned short *in)
{
    unsigned char *end = out + 2;
    int shift = 8;
    unsigned char *p = out;
    do {
        *p = *in >> shift;
        ++p;
        shift -= 8;
    } while (p < end);
}
