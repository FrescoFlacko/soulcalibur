/* @unit 8c243aa8-8c243b80 @shc 5.1r08 -noextra */
typedef signed short Sint16;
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

extern NJS_TEXMEMLIST *_nj_texmemlist;
extern Uint32 _nj_texmemsize;
extern Uint32 g_nj_tex_memlist_index;
extern void njSetTextureParam();
extern void njSetPaletteBankLN();

void njSetFlagAddrAllTexture(Uint32 globalIndex, Uint32 flag, void *addr)
{
    Uint32 i;
    NJS_TEXMEMLIST *p;

    for (i = 0; i < _nj_texmemsize; i++) {
        p = &_nj_texmemlist[i];
        if (p->globalIndex == globalIndex) {
            p->texflag |= flag;
            p->texinfo.texaddr = addr;
            if (flag & 2) {
                p->count = 1;
                njSetTextureParam(p);
                njSetPaletteBankLN(p, p->bank);
            }
        }
    }
}

NJS_TEXINFO *njTexMemList(void)
{
    Uint32 i;
    Uint32 cur = g_nj_tex_memlist_index;
    NJS_TEXMEMLIST *list = _nj_texmemlist;

    if (list[cur].globalIndex == -1) {
        i = cur;
    } else {
        for (i = 0; i < _nj_texmemsize; i++) {
            if (list[i].globalIndex == -1)
                break;
        }
    }
    return &list[i].texinfo;
}
