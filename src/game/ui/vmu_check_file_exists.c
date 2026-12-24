/* @unit 8c0c0840-8c0c08a0 @fill NOP:00 -round=zero -speed */
/* Memory unit: 0 if it holds a file of this kind, otherwise -1. */
#include "game/raw_access.h"

typedef struct {
    int name;
    char pad_04[0x1C];
} SaveFileKind;

extern SaveFileKind g_save_file_kinds[];
extern int buGetFileInfo(int a, int b, void *out);

int vmu_check_file_exists(int drive, int kind)
{
    int result;
    int buffer[5];
    register SaveFileKind *save_file_kind = &g_save_file_kinds[kind];
    result = buGetFileInfo(drive, save_file_kind->name, buffer);
    if (result == 0)
        result = 0;
    else
        result = -1;
    return result;
}
