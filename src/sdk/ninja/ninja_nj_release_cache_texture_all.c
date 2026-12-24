/* @unit 8c243564-8c24360c @shc 5.1r08 -noextra */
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
extern void njCacheTextureFree();
extern void njFreeTexMemList();

void njReleaseCacheTextureAll(void)
{
    Uint32 i;

    for (i = 0; i < _nj_texmemsize; i++) {
        if (_nj_texmemlist[i].texflag & 1) {
            njCacheTextureFree(_nj_texmemlist[i].texinfo.texaddr);
            _nj_texmemlist[i].texflag &= ~1;
            if (_nj_texmemlist[i].texflag == 0)
                njFreeTexMemList(&_nj_texmemlist[i]);
        }
        if (_nj_texmemlist[i].globalIndex != -1)
            if (_nj_texmemlist[i].texflag == 0)
                njFreeTexMemList(&_nj_texmemlist[i]);
    }
}
