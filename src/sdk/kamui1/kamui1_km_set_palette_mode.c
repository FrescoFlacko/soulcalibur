/* @unit 8c223da0-8c223f40 @fill 00:0900:0900 @poolalign 32 @shc 5.1r08 */
typedef union {
    unsigned long dwPacked;
    struct {
        unsigned char bBlue, bGreen, bRed, bAlpha;
    } byte;
} KMPACKEDARGB;
typedef struct {
    unsigned int dwPaletteData[1024];
} KMPALETTEDATA;
typedef struct {
    unsigned int pad0[28];
    float fFaceColorAlpha, fFaceColorRed, fFaceColorGreen, fFaceColorBlue;
    float fOffsetColorAlpha, fOffsetColorRed, fOffsetColorGreen, fOffsetColorBlue;
    unsigned int pad1, isp, tsp, tcw;
} KMSTRIPCONTEXT;
extern volatile unsigned int kmiDevicePaletteMode;
extern volatile unsigned int kmiBackgroundISP, kmiBackgroundTSP, kmiBackgroundTexture,
    kmiBackgroundBaseColor, kmiBackgroundOffsetColor;
extern int kmiWriteRegister(int, int);

int kmSetPaletteMode(unsigned int mode)
{
    if (mode & ~3) {
        return 0;
    } else {
        kmiDevicePaletteMode = mode;
        kmiWriteRegister(0x108, mode);
        return 0;
    }
}

int kmSetPaletteData(KMPALETTEDATA *palette)
{
    int i;
    int n = 1024;
    for (i = 0; i < n; i++) {
        kmiWriteRegister(0x1000 + i * 4, palette->dwPaletteData[i]);
    }
    return 0;
}

int kmSetPaletteBankData(int bank, int count, KMPALETTEDATA *palette)
{
    int i;
    unsigned int reg;
    unsigned int *color;
    int end;

    count += bank;
    end = count > 1024 ? 1023 : count;
    i = bank;
    reg = 0x1000 + bank * 4;
    color = &palette->dwPaletteData[bank];
    if (i < end) {
        do {
            kmiWriteRegister(reg, *color);
            color++;
            i++;
            reg += 4;
        } while (i < end);
    }
    return 0;
}

int kmSetBorderColor(KMPACKEDARGB color)
{
    kmiWriteRegister(0x40, color.dwPacked);
    return 0;
}

int kmSetBackGroundRenderState(KMSTRIPCONTEXT *ctx)
{
    kmiBackgroundBaseColor =
        ((int)(ctx->fFaceColorAlpha * 255.0f) << 24) | ((int)(ctx->fFaceColorRed * 255.0f) << 16) |
        ((int)(ctx->fFaceColorGreen * 255.0f) << 8) | (int)(ctx->fFaceColorBlue * 255.0f);
    kmiBackgroundOffsetColor = ((int)(ctx->fOffsetColorAlpha * 255.0f) << 24) |
                               ((int)(ctx->fOffsetColorRed * 255.0f) << 16) |
                               ((int)(ctx->fOffsetColorGreen * 255.0f) << 8) |
                               (int)(ctx->fOffsetColorBlue * 255.0f);
    kmiBackgroundISP = ctx->isp;
    kmiBackgroundTSP = ctx->tsp;
    kmiBackgroundTexture = ctx->tcw;
    return 0;
}
