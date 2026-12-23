/* @unit 8c1019b8-8c1019e0 @fill 00 @shc 5.1r08 -noextra -speed */
extern int _errno;

int _strchek(char *text, char *start)
{
    int length;

    if (*text) {
        if ((length = text - start) >= 512) {
            _errno = 1104;
            return 1;
        }
    }
    return 0;
}
