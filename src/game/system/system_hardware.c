/* @unit 8c0c3940-8c0c3ae0 @fill NOP:00 -round=zero -speed */
/* Starts and shuts down the hardware and the Katana libraries. */
#include <smachine.h>

extern unsigned int k_sbinit_bss_end; /* end of the BSG section */
extern int g_peripheral_work_0[], g_peripheral_work_1[];
extern int g_gdfs_dir_buffer[], g_gdfs_work_buffer[];
extern void syHwInit(void);
extern void syMallocInit(void *heap, unsigned int size);
extern void njInitSystem(int mode, int frame, int count);
extern void syHwInit2(void);
extern void pdInitPeripheral(int logic, void *recv, void *send);
extern void syRtcInit(void);
extern int gdFsInit(int files, void *work, int buffers, void *dir);
extern void syBtExit(void);
extern void gdFsFinish(void);
extern void syRtcFinish(void);
extern void pdExitPeripheral(void);
extern void njExitSystem(void);
extern void syMallocFinish(void);
extern void syHwFinish(void);
void system_shutdown_hardware(void);

#define ALIGN32(p) (((unsigned int)(p) & ~31) + 0x20)
#define HEAP_AREA (((k_sbinit_bss_end | 0x80000000) & 0xFFFFFFE0) + 0x20)
#define HEAP_SIZE (((k_sbinit_bss_end & 0xE0000000) | 0x0D000000) - HEAP_AREA)

/* Bring up the hardware, the heap, the video mode, the pads and the disc. */
void system_init_hardware(int mode, int frame, int count)
{
    int i;
    int err;
    void *work, *dir;

    set_imask(15);
    syHwInit();
    syMallocInit((void *)HEAP_AREA, HEAP_SIZE);
    njInitSystem(mode, frame, count);
    syHwInit2();
    pdInitPeripheral(0, g_peripheral_work_0, g_peripheral_work_1);
    syRtcInit();
    set_imask(0);
    work = (void *)ALIGN32(g_gdfs_work_buffer);
    dir = (void *)ALIGN32(g_gdfs_dir_buffer);
    for (i = 8; i > 0; i--) {
        err = gdFsInit(12, work, 1024, dir);
        if (err == -23 || err == -33) {
            system_shutdown_hardware();
            syBtExit();
        } else if (err == 0)
            break;
    }
    if (i == 0) {
        system_shutdown_hardware();
        syBtExit();
    }
}

void system_shutdown_hardware(void)
{
    gdFsFinish();
    syRtcFinish();
    pdExitPeripheral();
    njExitSystem();
    syMallocFinish();
    syHwFinish();
    set_imask(15);
}
