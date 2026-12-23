/* dc/include/string.h - freestanding <string.h> for SH4ZAM; the game's own SDK runtime
   (src/sdk/runtime: memcpy, memset, memmove, strlen, ...) provides the definitions. */
#ifndef DC_STRING_H
#define DC_STRING_H
#include <stddef.h>
void *memcpy(void *, const void *, size_t);
void *memmove(void *, const void *, size_t);
void *memset(void *, int, size_t);
int memcmp(const void *, const void *, size_t);
size_t strlen(const char *);
#endif
