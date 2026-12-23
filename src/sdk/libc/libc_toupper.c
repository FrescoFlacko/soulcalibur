/* @unit 8c1034ac-8c1034c8 @shc 5.1r08 -noextra */
extern unsigned char _ctype[];

int toupper(int c)
{
    if (_ctype[(unsigned char)c] & 2)
        return c - 32;
    return c;
}
