/* @unit 8c234c20-8c234ea0 @shc 5.1r08 -noextra */
typedef signed char Sint8;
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

typedef struct {
    void *filename;
    Uint32 attr;
    NJS_TEXMEMLIST *texaddr;
} NJS_TEXNAME;

typedef struct {
    NJS_TEXNAME *textures;
    Uint32 nbTexture;
} NJS_TEXLIST;

typedef struct {
    Sint32 n;
    Sint32 globalIndex;
    Sint32 texerr;
    Sint32 gderr;
    Sint32 gdstat;
} NJS_TEXERRSTAT;

typedef struct {
    Uint32 leading_context[38];
    Uint32 isp_tsp_parameter;
    Uint32 texture_parameter;
} NJS_CONTEXT;

extern Uint32 _nj_user_globalIndex;
extern void *_nj_texture_buffer_st;
extern Uint32 _nj_texture_buffer_max_size;
extern Sint32 _nj_loadtexreq_mode_;
extern Sint8 _nj_current_texture_path[];
extern NJS_TEXSURFACE _nj_tex_err_surface;
extern Sint32 _nj_loadtexreq_i_;
extern NJS_TEXERRSTAT _nj_texerr_;
extern NJS_TEXLIST *_nj_current_texlist;
extern Uint32 _nj_current_texture;
extern Uint32 _nj_current_texture_bank;
extern NJS_CONTEXT *_nj_current_ctx_;
extern Uint32 _nj_texglobal_color_;
extern Uint32 _nj_tex_max_free_size;
extern void njInitTexMemList();
extern void njReleaseTextureAll(void);
extern void njReleaseCacheTextureAll(void);
extern Sint32 njLoadTextureLN(NJS_TEXLIST *texlist, Uint32 n);
extern void kmSetVertexRenderState();
extern void kmGetFreeTextureMem(Uint32 *size, Uint32 *largest);
extern void kmGarbageCollectTexture();
extern void njSetTextureParam(NJS_TEXMEMLIST *list);
void njInitTextureErrStat(void);

void njInitTextureGlobalIndex(Uint32 globalIndex)
{
    if (globalIndex >= 0xfffffff0)
        _nj_user_globalIndex = 0xffffffef;
    else
        _nj_user_globalIndex = globalIndex;
}

void njInitTextureBuffer(void *addr, Uint32 size)
{
    _nj_texture_buffer_st = addr;
    _nj_texture_buffer_max_size = size / 2048 * 2048;
}

void njInitTexture(NJS_TEXMEMLIST *addr, Uint32 n)
{
    njInitTexMemList(addr, n);
    _nj_current_texture_path[0] = 0;
    _nj_loadtexreq_mode_ = 2;
    _nj_loadtexreq_i_ = 0;
    _nj_tex_err_surface.Type = 0;
    _nj_tex_err_surface.BitDepth = 0;
    _nj_tex_err_surface.PixelFormat = 0;
    _nj_tex_err_surface.nWidth = 0;
    _nj_tex_err_surface.nHeight = 0;
    _nj_tex_err_surface.TextureSize = 0;
    _nj_tex_err_surface.fSurfaceFlags = 0;
    _nj_tex_err_surface.pSurface = 0;
}

void njExitTexture(void)
{
    njReleaseTextureAll();
    njReleaseCacheTextureAll();
    _nj_tex_err_surface.Type = 0;
    _nj_tex_err_surface.BitDepth = 0;
    _nj_tex_err_surface.PixelFormat = 0;
    _nj_tex_err_surface.nWidth = 0;
    _nj_tex_err_surface.nHeight = 0;
    _nj_tex_err_surface.TextureSize = 0;
    _nj_tex_err_surface.fSurfaceFlags = 0;
    _nj_tex_err_surface.pSurface = 0;
}

Sint32 njLoadTexture(NJS_TEXLIST *texlist)
{
    Uint32 i;

    njInitTextureErrStat();
    if (texlist->nbTexture <= 0) {
        _nj_texerr_.texerr = 1;
        return -1;
    }
    for (i = 0; i < texlist->nbTexture; i++) {
        if (njLoadTextureLN(texlist, i) < 0) {
            _nj_texerr_.n = i;
            return -1;
        }
    }
    return 1;
}

Sint32 njSetTexture(NJS_TEXLIST *texlist)
{
    if (texlist == 0)
        return -1;
    _nj_current_texlist = texlist;
    return 1;
}

Sint32 njSetTextureNum(Uint32 n)
{
    NJS_TEXNAME *name;
    NJS_TEXMEMLIST *list;
    list = _nj_current_texlist->textures[n].texaddr;
    if (list->globalIndex != _nj_current_texture || _nj_current_texture_bank != list->bank) {
        _nj_current_texture = list->globalIndex;
        _nj_current_texture_bank = list->bank;
        n = _nj_current_ctx_->isp_tsp_parameter;
        n &= ~0x3f;
        n |= list->tspparambuffer & 0x3f;
        _nj_current_ctx_->isp_tsp_parameter = n;
        n = list->texparambuffer;
        if ((n & 0x1fffff) > 0x100000)
            return -1;
        _nj_texglobal_color_ = list->texinfo.texsurface.Type >> 16;
        _nj_current_ctx_->texture_parameter = n;
        kmSetVertexRenderState(_nj_current_ctx_);
    }
    return 1;
}

Uint32 njCalcTexture(Uint32 flag)
{
    Uint32 size;
    Uint32 largest;
    if (flag == 2) {
        return _nj_tex_max_free_size;
    } else {
        kmGetFreeTextureMem(&size, &largest);
        if (flag == 0) {
            return size;
        } else {
            return largest;
        }
    }
}

void njSetTexturePath(const Sint8 *path)
{
    _builtin_strcpy(_nj_current_texture_path, path);
}

void njGarbageTexture(NJS_TEXMEMLIST *addr, Uint32 n)
{
    Uint32 i;

    kmGarbageCollectTexture();
    for (i = 0; i < n; i++) {
        if (addr[i].globalIndex != -1)
            njSetTextureParam(&addr[i]);
    }
}

NJS_TEXERRSTAT *njGetTextureErrStat(void)
{
    return &_nj_texerr_;
}

void njInitTextureErrStat(void)
{
    _nj_texerr_.n = -1;
    _nj_texerr_.globalIndex = -1;
    _nj_texerr_.texerr = 0;
    _nj_texerr_.gderr = 0;
    _nj_texerr_.gdstat = 0;
}
