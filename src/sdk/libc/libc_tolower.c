/* @unit 8c100ef0-8c100f0c @shc 5.1r08 -noextra */
extern unsigned char _ctype[];

int tolower(int c)
{
    if (_ctype[(unsigned char)c] & 1)
        return c + 32;
    return c;
}
