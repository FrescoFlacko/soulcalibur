/* @unit 8c100bf8-8c100c2c @fill 00 @shc 5.1r08 -noextra */
int memcmp(int left, int source, unsigned int count)
{
    unsigned int i;
    const signed char *right = (const signed char *)source;
    if (count == 0)
        return 0;
    for (i = 0; i < count; ++i) {
        if (*(const signed char *)left++ != *right++)
            break;
    }
    return ((const unsigned char *)left)[-1] - (unsigned char)right[-1];
}
