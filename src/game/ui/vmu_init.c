/* @unit 8c0c0360-8c0c0400 -round=zero -speed */
/* Memory unit: starts the backup library; is it ready or busy? */
#include "game/raw_access.h"

typedef struct {
    int status;
    char pad_04[0x40 - 0x04];
    int done;
} VmuState;

extern volatile int g_vmu_init_done;
extern VmuState g_vmu_state[];
extern char g_vmu_backup_work[];
extern int g_vmu_drive_numbers[];
extern int vmu_on_init_done();
extern void buInit(int a, int b, void *work, int (*func)());
extern int buStat(int drive);

void vmu_init(void)
{
    int i;
    VmuState *vmu_state;

    g_vmu_init_done = 0;
    buInit(122, 255, g_vmu_backup_work, vmu_on_init_done);
    vmu_state = g_vmu_state;
    for (i = 0; i < 8; i++) {
        vmu_state->done = 0;
        vmu_state++;
    }
    while (g_vmu_init_done == 0)
        ;
}

int vmu_is_ready(int unit)
{
    return g_vmu_state[unit].status;
}

int vmu_is_busy(int unit)
{
    int drive = g_vmu_drive_numbers[unit];

    drive = buStat(drive) == 0 ? 0 : 1;
    return drive;
}
