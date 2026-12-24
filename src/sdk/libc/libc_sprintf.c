/* @unit 8c0fef40-8c0fef7c @fill 00 @shc 5.1r08 -noextra */
typedef char *va_list;
#define va_start(ap, param)                                                     \
    ((ap) = ((unsigned int)((char *)&(param) + sizeof(param)) % 4u              \
                 ? (char *)&(param) + sizeof(param) + (4u - sizeof(param) % 4u) \
                 : (char *)&(param) + sizeof(param)))
extern int _fmtout(int, unsigned int, void *, const char *, char *);

/* runtime_sprintf */
int sprintf(char *destination, const char *format, ...)
{
    va_list arguments;
    va_start(arguments, format);
    return _fmtout(1, 0, destination, format, arguments);
}
