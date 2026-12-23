/* @unit 8c2455ec-8c245618 @shc 5.1r08 -noextra */
typedef int Sint32;
extern Sint32 toupper();

void strupr(char *s)
{
    char *p;
    int c;
    int i;

    p = s;
    while (*p) {
        *p = toupper(*p);
        p++;
    }
    *p = 0;
}
