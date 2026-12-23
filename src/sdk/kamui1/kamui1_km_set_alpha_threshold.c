/* @unit 8c223c20-8c223ce0 @fill 0900:0900:0900 @poolalign 32 @shc 5.1r08 -noextra */
typedef union {
    unsigned long dwPacked;
    struct {
        unsigned char bBlue, bGreen, bRed, bAlpha;
    } byte;
} KMPACKEDARGB;
extern int kmiWriteRegister(int, int);
extern volatile unsigned long kmiDeviceAlphaThreshold;
extern volatile unsigned long kmiFBWriteControl;

int kmSetAlphaThreshold(unsigned long threshold)
{
    unsigned long value;

    if (threshold & 0x80000000) {
        threshold = 0;
    }
    if (threshold & 0x7fffff00) {
        threshold = 255;
    }
    kmiDeviceAlphaThreshold = threshold;
    value = kmiFBWriteControl & 0xff00ffff;
    value |= (unsigned char)threshold << 15;
    kmiFBWriteControl = value;
    kmiWriteRegister(0x48, value);
    return 0;
}

int kmySetCullingValue(float value)
{
    kmiWriteRegister(120, *(int *)&value & 0x7fffffff);
    return 0;
}

int kmSetColorClampValue(KMPACKEDARGB max, KMPACKEDARGB min)
{
    kmiWriteRegister(0xbc, max.dwPacked);
    kmiWriteRegister(0xc0, min.dwPacked);
    return 0;
}

/* kmSetFogTableColor */
int kmSetFogTableColor(KMPACKEDARGB color)
{
    kmiWriteRegister(0xb0, color.dwPacked);
    return 0;
}
