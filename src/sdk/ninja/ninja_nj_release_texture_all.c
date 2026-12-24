/* @unit 8c24360c-8c2436d4 @shc 5.1r08 -noextra */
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
extern Uint32 _nj_current_texture;
extern void kmFreeTexture();
extern void njFreeTexMemList();

void njReleaseTextureAll(void)
{
    Uint32 i;

    for (i = 0; i < _nj_texmemsize; i++) {
        if (_nj_texmemlist[i].texflag == 2) {
            kmFreeTexture(&_nj_texmemlist[i].texinfo.texsurface);
            _nj_texmemlist[i].texflag &= ~2;
            if (_nj_texmemlist[i].texflag == 0) {
                njFreeTexMemList(&_nj_texmemlist[i]);
            } else {
                _nj_texmemlist[i].count = 0;
                _nj_texmemlist[i].texinfo.texsurface.pSurface = 0;
            }
        } else if (_nj_texmemlist[i].texflag == 4) {
            njFreeTexMemList(&_nj_texmemlist[i]);
        }
        if (_nj_texmemlist[i].globalIndex != -1)
            if (_nj_texmemlist[i].texflag == 0)
                njFreeTexMemList(&_nj_texmemlist[i]);
    }
    _nj_current_texture = -1;
}
