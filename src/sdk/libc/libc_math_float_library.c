/* @unit 8c0feec4-8c0feef0 @fill 00:0009 @shc 5.1r08 -align16 -noextra -macsave=1 */
extern int _rnext;

int rand(void)
{
    _rnext = _rnext * 1103515245 + 12345;
    return ((unsigned int)_rnext >> 16) & 0x7fff;
}
