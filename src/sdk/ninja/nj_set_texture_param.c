/* @unit 8c2436d4-8c243818 @fill 00 @shc 5.1r08 -noextra */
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

Uint32 ConvertUVnum(Uint32 n)
{
    if (n == 8)
        n = 0;
    else if (n == 16)
        n = 1;
    else if (n == 32)
        n = 2;
    else if (n == 64)
        n = 3;
    else if (n == 128)
        n = 4;
    else if (n == 256)
        n = 5;
    else if (n == 512)
        n = 6;
    else if (n == 1024)
        n = 7;
    return n;
}

void njSetTextureParam(NJS_TEXMEMLIST *list)
{
    NJS_TEXSURFACE *surface = &list->texinfo.texsurface;
    register Uint32 param;
    Uint32 flags;
    Uint32 tsp;
    Uint32 u;
    register Uint32 type;
    Sint32 bank;

    u = ConvertUVnum(surface->nWidth);
    u <<= 3;
    u &= ~7;
    tsp = u | ConvertUVnum(surface->nHeight);
    list->tspparambuffer = tsp;
    flags = surface->fSurfaceFlags;
    param = ((flags & 1) & 1) << 31;
    param &= 0xbfffffff;
    param |= (flags & 8) << 27;
    param = (param & 0xc7ffffff) | (surface->PixelFormat & 0x38000000);
    param &= 0xfbffffff;
    param |= (~(flags & 4) & 4) << 24;
    param &= 0xfdffffff, param |= (flags & 16) << 21;
    param &= 0xff800000;
    param |= (Uint32)surface->pSurface >> 3;
    type = list->texinfo.texsurface.Type;
    type = (type >> 16) & 0xff00;
    switch (type) {
    case 0x500:
    case 0x600:
        bank = list->bank & 0x3f;
        param = (param & 0xf81fffff) | (bank << 21);
        break;
    case 0x700:
    case 0x800:
        bank = list->bank & 0x30;
        param = (param & 0xf81fffff) | (bank << 21);
        break;
    }
    list->texparambuffer = param;
}
