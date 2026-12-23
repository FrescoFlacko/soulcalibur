/* @unit 8c1030d0-8c103114 @fill 00 @shc 5.1r13 -noextra -fpu=double */
int _duchek(long double value)
{
    unsigned long *word = (unsigned long *)&value + 1;
    if ((*word & 0x7ff00000UL) != 0x7ff00000UL)
        return 0;
    if (*word & 0x000fffffUL)
        return 1;
    if (*--word)
        return 1;
    return 2;
}
