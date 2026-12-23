/* dc/include/stdio.h - freestanding <stdio.h> for SH4ZAM's version helpers: declarations only
   (the game's SDK runtime provides sprintf/vsprintf; nothing here is linked unless called). */
#ifndef DC_STDIO_H
#define DC_STDIO_H
#include <stddef.h>
#include <stdarg.h>
int sprintf(char *, const char *, ...);
int snprintf(char *, size_t, const char *, ...);
int vsprintf(char *, const char *, va_list);
int vsnprintf(char *, size_t, const char *, va_list);
#endif
