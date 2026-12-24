/* @unit 8c0fefa8-8c0fefc4 @fill 00 @shc 5.1r08 -noextra */
char *strchr(const char *text, int value)
{
    const signed char *p = (const signed char *)text;
    register int target = (signed char)value;
    while (*p != target) {
        if (*p == 0)
            return 0;
        ++p;
    }
    return (char *)p;
}
