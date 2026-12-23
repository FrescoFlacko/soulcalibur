/* @unit 8c0ff0bc-8c0ff0e4 @fill 00 @shc 5.1r08 -noextra */
extern int _fmtout(int mode, int handle, char *output, const char *format, void *args);

/* manual: Forward the buffer, format, and argument cursor to the formatting engine. */
int vsprintf(char *output, const char *format, void *args)
{
    return _fmtout(1, 0, output, format, args);
}
