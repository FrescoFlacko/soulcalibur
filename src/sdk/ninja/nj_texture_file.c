/* @unit 8c245064-8c2452fe @shc 5.1r08 -noextra */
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
    Sint32 n;
    Sint32 globalIndex;
    Sint32 texerr;
    Sint32 gdferr;
    Sint32 gdstat;
} NJS_TEXERRSTAT;

extern NJS_TEXERRSTAT _nj_texerr_;
extern NJS_TEXMEMLIST *_nj_texmemlist;
extern Uint32 _nj_texmemsize;
extern Sint32 njTexFread();
extern void njTexFseek();
typedef struct {
    Uint32 id;
    Uint32 size;
    Uint32 globalIndex;
} NJS_GBIX;

extern Sint32 kmLoadTexture();
extern Sint32 kmQueryFinishLastTextureDMA();
extern Sint32 njCreateTextureSurface();
extern void *njCacheTextureMalloc();
extern void njMemCopy();
extern Sint32 strlen();
extern void strupr();
extern Sint32 runtime_slow_strcmp1();
extern char *strcat();
extern Sint32 njSearchTexList();
extern char _nj_fileext[3][5];
extern Sint32 _nj_tex_ext_;

extern char _nj_current_texture_path[];
extern char k_nj_pvr_extension[];
extern Uint32 _nj_user_globalIndex;

Sint32 njTexDownloadMipMap(void *tex, NJS_TEXINFO *info)
{
    if (tex == 0) {
        if (kmLoadTexture(&info->texsurface, info->texaddr, 0, 0) != 0)
            goto err;
    } else {
        if (kmLoadTexture(&info->texsurface, tex, 0, 0) != 0) {
        err:
            _nj_texerr_.texerr = 8;
            return -8;
        }
    }
    while (kmQueryFinishLastTextureDMA() != 0)
        ;
    return 1;
}

void *njTexDownloadCache(void *tex, NJS_TEXINFO *info)
{
    volatile Uint32 savedType;
    Uint32 type;
    Uint32 category;
    Uint32 width;
    Uint32 height;
    Uint32 size;
    void *p;

    type = info->texsurface.Type;
    width = info->texsurface.nWidth;
    height = info->texsurface.nHeight;
    category = type;
    savedType = type;
    category >>= 16;
    if (njCreateTextureSurface(&info->texsurface, width, height, category) != 1) {
        _nj_texerr_.texerr = 4;
        return (void *)-4;
    }
    info->texsurface.Type |= savedType;
    size = info->texsurface.TextureSize;
    p = njCacheTextureMalloc(size);
    if (p == 0) {
        _nj_texerr_.texerr = 7;
        return (void *)-7;
    }
    njMemCopy(p, info->texaddr, size);
    info->texaddr = p;
    return p;
}

Sint32 njCheckFileName(char *dst, char *name)
{
    char ext[8];
    Sint32 i;
    Sint32 length;

    length = strlen(name);
    _builtin_strcpy(ext, &name[length - 4]);
    strupr(ext);
    if (ext[0] == '.') {
        for (i = 0; i < 3; i++) {
            if (runtime_slow_strcmp1(ext, _nj_fileext[i]) == 0)
                break;
        }
        switch (i) {
        default:
            _nj_tex_ext_ = i;
            _builtin_strcpy(dst, _nj_current_texture_path);
            strcat(dst, name);
            return 1;
        case 3:
            break;
        }
    }
    _builtin_strcpy(dst, _nj_current_texture_path);
    strcat(dst, name);
    strcat(dst, k_nj_pvr_extension);
    _nj_tex_ext_ = 0;
    return 1;
}

Uint32 njGetFileGlobalIndex(NJS_TEXNAME *name)
{
    volatile Uint32 id;
    volatile Sint32 size;
    volatile NJS_GBIX hdr;
    Uint32 globalIndex;

    if (name->attr & 0x800000) {
        globalIndex = (Uint32)name->texaddr;
    } else {
        if (_nj_tex_ext_ == 0) {
            do {
                if (njTexFread(&id, 4) < 0)
                    return -1;
                switch (id) {
                case 0x58494247:
                    njTexFseek(-4, 1);
                    if (njTexFread(&hdr, 12) < 0)
                        return -1;
                    break;
                default:
                    if (njTexFread(&size, 4) < 0)
                        return -1;
                    njTexFseek(size, 1);
                    break;
                }
            } while (id != 0x54525650 && id != 0x58494247);
            if (id == 0x58494247) {
                globalIndex = hdr.globalIndex;
            } else {
                while (njSearchTexList(_nj_texmemlist, _nj_texmemsize, _nj_user_globalIndex) != -1)
                    _nj_user_globalIndex--;
                globalIndex = _nj_user_globalIndex;
            }
        } else {
            while (njSearchTexList(_nj_texmemlist, _nj_texmemsize, _nj_user_globalIndex) != -1)
                _nj_user_globalIndex--;
            globalIndex = _nj_user_globalIndex;
        }
    }
    njTexFseek(0, 0);
    return globalIndex;
}
