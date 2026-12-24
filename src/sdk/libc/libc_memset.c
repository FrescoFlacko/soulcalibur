/* @unit 8c0fed6c-8c0fed84 @fill 00 @shc 5.1r08 -noextra */
int memset(int destination, int value, int size)
{
    unsigned int i;
    char *p = (char *)destination;
    for (i = 0; i < (unsigned int)size; ++i)
        *p++ = value;
    return destination;
}
