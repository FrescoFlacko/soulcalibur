/* @unit 8c223ce0-8c223da0 @fill 00:0900:0900 @poolalign 32 @shc 5.1r08 -noextra */
typedef union {
    unsigned long dwPacked;
    struct {
        unsigned char bBlue, bGreen, bRed, bAlpha;
    } byte;
} KMPACKEDARGB;
typedef union {
    unsigned long dw;
    unsigned short w;
} FOGDENSITY;
extern int kmiWriteRegister(int, int);

/* kmSetFogVertexColor */
int kmSetFogVertexColor(KMPACKEDARGB color)
{
    kmiWriteRegister(0xb4, color.dwPacked);
    return 0;
}

int kmSetFogTable(float *table)
{
    int i;
    int current;
    int previous;
    int value;

    i = 128;
    current = (int)(table[127] * 255.0f) & 0xff;
    do {
        i--;
        previous = current;
        current = (int)(table[i] * 255.0f) & 0xff;
        value = (unsigned short)((current << 8) | previous);
        kmiWriteRegister(0x200 + i * 4, value);
    } while (i != 0);
    return 0;
}

/* kmSetFogDensity */
int kmSetFogDensity(unsigned long density)
{
    FOGDENSITY d;
    d.dw = density;
    kmiWriteRegister(0xb8, d.dw);
    return 0;
}
