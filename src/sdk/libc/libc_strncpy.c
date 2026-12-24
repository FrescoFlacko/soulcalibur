/* @unit 8c0ff03c-8c0ff06c @fill 00 @shc 5.1r08 -noextra */
int strncpy(int destination, int source, int size)
{
    char *d = (char *)destination;
    char *s = (char *)source;
    unsigned int i;
    for (i = 0; i < (unsigned int)size && *s; ++i)
        *d++ = *s++;
    for (; i < (unsigned int)size; ++i)
        *d++ = 0;
    return destination;
}
