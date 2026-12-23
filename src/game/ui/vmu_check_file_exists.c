/* @unit 8c0c0840-8c0c08a0 @fill NOP:00 -round=zero -speed */
#include "game/raw_access.h"

typedef struct {
    int name;
    char pad_04[0x1C];
} SaveFileKind;

extern SaveFileKind g_save_file_kinds[];
extern int buGetFileInfo(int a, int b, void *out);

int vmu_check_file_exists(int a, int n)
{
    int r; int buf[5]; register SaveFileKind *e = &g_save_file_kinds[n]; r = buGetFileInfo(a, e->name, buf);
    if (r == 0) r = 0; else r = -1;
    return r;
}
