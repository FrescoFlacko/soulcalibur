/* @unit 8c0feb80-8c0feb8c @shc 5.1r08 -noextra */
extern long strtol();

int atol(char *s)
{
    return strtol(s, 0, 10);
}
