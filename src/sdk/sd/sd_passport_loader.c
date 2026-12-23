/* @unit 8c21cd94-8c21ce30 @fill 00 @shc 5.1r08 -noextra */
extern const char passport_root_directory[];
extern const char k_passport_loader_filename[]; /* passport_loader_filename */
extern void passport_boot_entry(void);
int gdFsChangeDir(const char *);
int gdFsOpen(const char *, void *);
int gdFsGetFileSctSize(int, int *);
int gdFsRead(int, int, void *);
void gdFsClose(int);
void system_shutdown_hardware(void); /* system_services_shutdown */
void syBtExit(void); /* syBtExit */

int LoadLoader(const char *filename, void (*entry)(void), int mode)
{
    int sectors;
    int result;
    int file;

    result = 0;
    gdFsChangeDir(passport_root_directory);
    file = gdFsOpen(filename, (void *)0);
    if (file != 0) {
        gdFsGetFileSctSize(file, &sectors);
        if (gdFsRead(file, sectors, (void *)entry) != 0)
            result = -1;
        gdFsClose(file);
    } else {
        result = -1;
    }
    system_shutdown_hardware();
    if (result)
        syBtExit();
    entry();
    return 1;
}

/* SwitchToPassport */
void SwitchToPassport(void)
{
    /* The original caller sets r6, although LoadLoader does not read it. */
    LoadLoader(k_passport_loader_filename, passport_boot_entry, 1);
}
