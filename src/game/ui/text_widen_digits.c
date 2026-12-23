/* @unit 8c04cd20-8c04cdc0 -round=zero -speed */
extern char *strcpy(char *, const char *);
extern char g_wide_digits[][2];
/* Rewrites a string so that ASCII digits become two-byte characters. */
char *text_widen_digits(char *s)
{
    char buf[256];
    char *d = buf;
    char *p = s;
    char c;
    while ((c = *p++) != 0) {
        *d++ = c;
        if (c < 0) *d++ = *p++;
        else if (c >= '0' && c <= '9') {
            c -= '0';
            d[-1] = g_wide_digits[c][0];
            *d++ = g_wide_digits[c][1];
        }
    }
    *d = 0;
    strcpy(s, buf);
    return s;
}
