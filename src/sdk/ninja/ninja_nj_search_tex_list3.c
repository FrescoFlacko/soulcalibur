/* @unit 8c243a60-8c243aa8 @shc 5.1r08 -noextra */
typedef signed short Sint16;
typedef int Sint32;
typedef unsigned int Uint32;

typedef struct {
    Uint32 Type;
    Uint32 BitDepth;
    Uint32 PixelFormat;
    Uint32 nWidth;
    Uint32 nHeight;
    Uint32 TextureSize;
    Uint32 fSurfaceFlags;
    Uint32 *pSurface;
    Uint32 *pVirtual;
    Uint32 *pPhysical;
} NJS_TEXSURFACE;

typedef struct {
    void *texaddr;
    NJS_TEXSURFACE texsurface;
} NJS_TEXINFO;

typedef struct {
    Uint32 globalIndex;
    Uint32 bank;
    Uint32 tspparambuffer;
    Uint32 texparambuffer;
    Uint32 texflag;
    NJS_TEXINFO texinfo;
    Sint16 count;
    Sint16 dummy;
} NJS_TEXMEMLIST;

Sint32 njSearchTexList3(NJS_TEXMEMLIST *list, Uint32 max, Uint32 globalIndex, Uint32 bank)
{
    Uint32 i;

    if (list == 0)
        return -1;
    {
        for (i = 0; i < max; i++) {
            if (list[i].globalIndex == globalIndex) {
                if (list[i].bank == bank)
                    return i;
            }
        }
    }
    return -1;
}
