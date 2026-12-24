/* @unit 8c0fef88-8c0fefa8 @fill 00 @shc 5.1r08 -noextra */
/* manual: Append unsigned bytes, including the terminator, and return the original destination. */
char *strcat(char *dst, const char *src)
{
    unsigned char *p = (unsigned char *)dst;
    const unsigned char *s = (const unsigned char *)src;

    while (*p)
        ++p;
    do {
    } while ((*p++ = *s++) != 0);
    return dst;
}
