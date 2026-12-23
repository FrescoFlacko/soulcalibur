/* @unit 8c22c5f4-8c22c65c @fill 00 @shc 5.1r08 -noextra */
extern int kbCfgIni_sub(void);
extern int syBtFlRead(int offset, unsigned char *destination, int size);
extern int shinobi_cache_ocwb(unsigned char *source, int size);

int kbCfgIni(void)
{
    int status;
    unsigned char reply[2];
    unsigned char *id;

    status = kbCfgIni_sub();
    id = reply;
    if (syBtFlRead(0x1a05e, id, 2) == 0) {
        if (id[0] != 255 || id[1] != 255) {
            unsigned char *saved_id = (unsigned char *)0x8c000070;
            *saved_id++ = id[0];
            *saved_id = id[1];
            shinobi_cache_ocwb((unsigned char *)0x8c000070, 2);
        }
    }
    return status;
}
