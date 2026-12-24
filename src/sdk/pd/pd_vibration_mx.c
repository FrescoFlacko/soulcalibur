/* @unit 8c21fa54-8c21fb28 @fill 00 @shc 5.1r08 -noextra */
extern char k_pd_vib_stop_unit[]; /* pd_vib_stop_param */
int pdVibIsReady(int port);
int pdVibStart(int port, void *pattern, int count);
int kdSetBlockWrite(int port, int function, int block, int phase, int a8, unsigned char *data,
                    int words);

int pdVibMxIsReady(int port)
{
    return pdVibIsReady(port);
}

int pdVibMxSetStopTime(int port, int time)
{
    unsigned int buffer;
    unsigned char *p;
    int result;
    if (!pdVibMxIsReady(port))
        return -2;
    buffer = 0;
    p = (unsigned char *)&buffer;
    *p++ = 0;
    *p++ = 2;
    *p++ = time;
    result = kdSetBlockWrite(port, 0x100, 0, 0, 0, (unsigned char *)&buffer, 1);
    if (result < 0)
        return -1;
    return 0;
}

int pdVibMxStart(int port, void *pattern)
{
    if (!pdVibMxIsReady(port))
        return -2;
    return pdVibStart(port, pattern, 1);
}

int pdVibMxStop(int port)
{
    if (!pdVibMxIsReady(port))
        return -2;
    return pdVibStart(port, (void *)k_pd_vib_stop_unit, 1);
}
