/* @unit 8c0feffc-8c0ff03c @fill 00 @shc 5.1r08 -noextra */
int strncmp(const char *left, const char *right, unsigned int count)
{
    const char *cursor = right;
    unsigned int i;
    if (count == 0)
        return 0;
    for (i = 0; i < count; ++i) {
        if (*left++ != *cursor++ || !left[-1])
            break;
    }
    return (unsigned char)left[-1] - (unsigned char)cursor[-1];
}
