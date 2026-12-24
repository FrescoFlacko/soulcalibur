/* @unit 8c04cd20-8c04cdc0 -round=zero -speed */
/* Digits for the Japanese font. */
extern char *strcpy(char *, const char *);
extern char g_wide_digits[][2];
/* Rewrites a string so that ASCII digits become two-byte characters. */
char *text_widen_digits(char *text)
{
    char buffer[256];
    char *out = buffer;
    char *in = text;
    char letter;
    while ((letter = *in++) != 0) {
        *out++ = letter;
        if (letter < 0)
            *out++ = *in++;
        else if (letter >= '0' && letter <= '9') {
            letter -= '0';
            out[-1] = g_wide_digits[letter][0];
            *out++ = g_wide_digits[letter][1];
        }
    }
    *out = 0;
    strcpy(text, buffer);
    return text;
}
