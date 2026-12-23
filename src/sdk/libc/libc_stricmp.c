/* @unit 8c0fdf64-8c0fdfc8 @shc 5.1r08 -noextra -optimize=0 */
extern int tolower();

int stricmp(char *a, char *b)
{
    while (*a != 0) {
        if (tolower(*a) != tolower(*b))
            break;
        a++;
        b++;
    }
    return *a - *b;
}
