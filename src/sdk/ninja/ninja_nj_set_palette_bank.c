/* @unit 8c244850-8c244ad8 @shc 5.1r08 -noextra */
typedef signed short Sint16;
typedef unsigned short Uint16;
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

typedef struct {
    void *filename;
    Uint32 attr;
    NJS_TEXMEMLIST *texaddr;
} NJS_TEXNAME;

typedef struct {
    NJS_TEXNAME *textures;
    Uint32 nbTexture;
} NJS_TEXLIST;

extern NJS_TEXMEMLIST *_nj_texmemlist;
extern Uint32 _nj_texmemsize;
typedef struct {
    unsigned int RenderState;
    int ParamType;
    int ListType;
    int ColorType;
    int UVFormat;
    int DepthMode;
    int CullingMode;
    int ScreenCoordination;
    int ShadingMode;
    int SelectModifier;
    int bZWriteDisable;
    int SRCBlendingMode;
    int DSTBlendingMode;
    int bSRCSel;
    int bDSTSel;
    int FogMode;
    int bUseSpecular;
    int bUseAlpha;
    int bIgnoreTextureAlpha;
    int ClampUV;
    int FlipUV;
    int FilterMode;
    int bSuperSampleMode;
    int MipMapAdjust;
    int TextureShadingMode;
    int bColorClamp;
    int PaletteBank;
    void *pTextureSurfaceDesc;
    float fFaceColorAlpha;
    float fFaceColorRed;
    float fFaceColorGreen;
    float fFaceColorBlue;
    float fOffsetColorAlpha;
    float fOffsetColorRed;
    float fOffsetColorGreen;
    float fOffsetColorBlue;
    unsigned int GlobalParam;
    unsigned int ISPParam;
    unsigned int TSPParam;
    unsigned int TextureParam;
} KMVERTEXCONTEXT;

extern KMVERTEXCONTEXT *_nj_current_ctx_;
extern NJS_TEXLIST *_nj_current_texlist;
extern Sint32 _nj_palette_bpp_;
extern Sint32 _nj_palette_mode_;
extern void kmSetVertexRenderState();
extern Sint32 njSearchTexList();
extern void kmSetPaletteMode();

typedef struct {
    void *data;
    Uint16 type;
    Sint16 mode;
    Sint16 bank;
    Sint16 num;
} NJS_PALETTE;

typedef struct {
    Sint32 size;
    unsigned char type;
    Sint16 mode;
    Sint16 bank;
    Sint16 num;
} NJS_PALFILE;

extern void njMemCopy4();
extern void njInitTextureErrStat();
extern Sint32 njTexFopen();
extern Sint32 njTexFread();
extern void njTexFclose();

void njSetPaletteBank(Sint32 bank)
{
    _nj_current_ctx_->PaletteBank = bank;
    kmSetVertexRenderState(_nj_current_ctx_);
}

void njSetPaletteBankLN(NJS_TEXMEMLIST *list, Uint32 bank)
{
    Sint32 mask = (list->texinfo.texsurface.Type >> 16) & 0xff00;

    switch (mask) {
    case 0x500:
    case 0x600:
        mask = 0x3f;
        break;
    case 0x700:
    case 0x800:
        mask = 0x30;
        break;
    default:
        return;
    }
    list->texparambuffer &= 0xf81fffff;
    mask &= bank;
    list->texparambuffer |= mask << 21;
    list->bank = bank;
}

void njSetPaletteBankNum(Uint32 n, Uint32 bank)
{
    NJS_TEXMEMLIST *list = _nj_current_texlist->textures[n].texaddr;

    njSetPaletteBankLN(list, bank);
}

void njSetPaletteBankNumG(Uint32 globalIndex, Uint32 bank)
{
    Sint32 n = njSearchTexList(_nj_texmemlist, _nj_texmemsize, globalIndex);

    if (n >= 0)
        njSetPaletteBankLN(&_nj_texmemlist[n], bank);
}

void njSetPaletteMode(Sint32 mode)
{
    Sint32 fmt;

    _nj_palette_mode_ = mode;
    switch (mode) {
    case 0:
        fmt = 0;
        _nj_palette_bpp_ = 16;
        break;
    case 1:
        fmt = 1;
        _nj_palette_bpp_ = 16;
        break;
    case 2:
        fmt = 2;
        _nj_palette_bpp_ = 16;
        break;
    case 6:
        fmt = 3;
        _nj_palette_bpp_ = 32;
        goto set;
    default:
        fmt = 0;
        _nj_palette_bpp_ = 16;
        break;
    }
set:
    kmSetPaletteMode(fmt);
}

Sint32 njGetPaletteMode(void)
{
    return _nj_palette_mode_;
}

void njSetPaletteData(Sint32 ofs, Sint32 num, void *data)
{
    Sint32 i;
    Uint16 *src;

    if (_nj_palette_bpp_ == 16) {
        src = data;
        for (i = ofs; i < ofs + num; i++)
            *(Uint32 *)((0x5f9000 + i * 4) | 0xa0000000) = *src++;
    } else {
        njMemCopy4((ofs * 4 + 0x5f9000) | 0xa0000000, data, num);
    }
}

void njGetPaletteData(Sint32 ofs, Sint32 num, void *data)
{
    Sint32 i;
    Uint16 *dst;

    if (_nj_palette_bpp_ == 16) {
        dst = data;
        for (i = ofs; i < ofs + num; i++)
            *dst++ = *(Uint32 *)(0x5f9000 + i * 4);
    } else {
        njMemCopy4(data, ofs * 4 + 0x5f9000, num);
    }
}

Sint32 njLoadPaletteFile(char *name, NJS_PALETTE *pal)
{
    Uint32 id;
    volatile NJS_PALFILE file;

    njInitTextureErrStat();
    if (njTexFopen(name) < 0)
        return -1;
    if (njTexFread(&id, 4) < 0) {
        njTexFclose();
        return -1;
    }
    switch (id) {
    case 0x4c505650:
        if (njTexFread(&file.size, 12) < 0) {
            njTexFclose();
            return -1;
        }
        njSetPaletteBank(file.mode);
        if (njTexFread(pal->data, file.size - 8) < 0) {
            njTexFclose();
            return -1;
        }
        pal->mode = file.mode;
        pal->bank = file.bank;
        pal->num = file.num;
        pal->type = file.type;
        break;
    default:
        njTexFclose();
        return -1;
    }
    njTexFclose();
    return 1;
}
