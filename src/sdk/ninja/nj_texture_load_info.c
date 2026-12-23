/* @unit 8c243e90-8c244140 @shc 5.1r08 -noextra */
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
    void *filename;
    Uint32 attr;
    void *texaddr;
} NJS_TEXNAME;

typedef struct {
    Sint32 n;
    Sint32 globalIndex;
    Sint32 texerr;
    Sint32 gdferr;
    Sint32 gdstat;
} NJS_TEXERRSTAT;

extern NJS_TEXERRSTAT _nj_texerr_;
extern void *_nj_texture_buffer_st;
extern Uint32 _nj_texture_buffer_max_size;
extern Sint32 njGetSurfacePvr(NJS_TEXINFO *info, Uint32 attr, Sint32 *size);
extern Sint32 njGetInfoPvr(NJS_TEXINFO *info, Uint32 attr, Sint32 *size);
extern Sint32 njTexFread(void *buf, Uint32 size);
extern Sint32 njTexFseek(Sint32 offset, Sint32 mode);
extern Sint32 njTexDownloadMipMap(Sint32 mode, NJS_TEXINFO *info);
extern void *njCacheTextureMalloc(Sint32 size);
extern void shinobi_cache_ocwb(void *addr, Uint32 size);
extern Sint32 kmLoadTexturePart(NJS_TEXSURFACE *surface, void *addr, Uint32 offset, Uint32 size);
extern Sint32 kmLoadTexture(NJS_TEXSURFACE *surface, void *addr, Sint32 a, Sint32 b);
extern Sint32 kmQueryFinishLastTextureDMA(void);
extern Sint32 kmFreeTexture(NJS_TEXSURFACE *surface);
extern Sint32 kmCreateTextureSurface(NJS_TEXSURFACE *surface, Sint32 width, Sint32 height,
                                     Uint32 type);
Sint32 njGetInfoMemory(NJS_TEXINFO *info);

Sint32 njLoadTexMemFromFile(NJS_TEXNAME *name, NJS_TEXINFO *info)
{
    Sint32 size;
    NJS_TEXNAME *tn;
    Sint32 unused_stack[4];
    Uint32 len;
    Sint32 ret;
    Uint32 done, n, type, max;

    tn = name;
    if ((ret = njGetSurfacePvr(info, name->attr, &size)) < 0)
        return ret;
    len = info->texsurface.TextureSize;
    size -= 8;
    if (size > (Sint32)len) {
        size = size - len;
    } else {
        len = size;
        size = 0;
    }
    if (max = _nj_texture_buffer_max_size, done = 0, len <= max)
        n = len;
    else
        n = max;
    type = info->texsurface.Type;
    type = (type >> 16) & 0xff00;
    if (type != 0x1000 && type != 0x1100) {
        if ((Sint32)len > 0) {
            do {
                if (njTexFread(_nj_texture_buffer_st, n) >= 0)
                    ;
                else
                    goto error;
                shinobi_cache_ocwb(_nj_texture_buffer_st, n);
                kmLoadTexturePart(&info->texsurface, _nj_texture_buffer_st, done, n);
                done += n;
                if (len - done < _nj_texture_buffer_max_size)
                    n = len - done;
                while (kmQueryFinishLastTextureDMA())
                    ;
            } while (done != len);
        }
    } else {
        if (njTexFread(_nj_texture_buffer_st, len) < 0)
            goto error;
        shinobi_cache_ocwb(_nj_texture_buffer_st, len);
        kmLoadTexture(&info->texsurface, _nj_texture_buffer_st, 0, 0);
        while (kmQueryFinishLastTextureDMA())
            ;
    }
    if (size > 0) {
        if (njTexFread(_nj_texture_buffer_st, size) < 0) {
        error:
            kmFreeTexture(&info->texsurface);
            return -1;
        }
    }
    return 1;
}

Sint32 njLoadCacheFromFile(NJS_TEXNAME *name, NJS_TEXINFO *info)
{
    Sint32 size;
    NJS_TEXNAME *tn;
    Sint32 unused_stack[4];
    Sint32 len, ret, rest;
    void *buf;

    tn = name;
    if ((ret = njGetInfoPvr(info, name->attr, &size)) < 0)
        return ret;
    len = info->texsurface.TextureSize;
    buf = njCacheTextureMalloc(len);
    if (buf == 0) {
        _nj_texerr_.texerr = 7;
        return -7;
    }
    rest = size - len - 8;
    if (njTexFread(buf, len) < 0)
        return -1;
    if (rest > 0)
        njTexFseek(rest, 1);
    info->texaddr = buf;
    return 1;
}

Sint32 njLoadTexMemFromMemory(NJS_TEXNAME *name, NJS_TEXINFO *info)
{
    Sint32 ret;

    if ((ret = njGetInfoMemory(info)) < 0)
        return ret;
    if ((ret = njTexDownloadMipMap(0, info)) < 0) {
        kmFreeTexture(&info->texsurface);
        return ret;
    }
    return 1;
}

Sint32 njLoadTexMemFromCache(NJS_TEXNAME *name, NJS_TEXINFO *info)
{
    Sint32 ret;

    if ((ret = njGetInfoMemory(info)) < 0)
        return ret;
    if ((ret = njTexDownloadMipMap(0, info)) < 0) {
        kmFreeTexture(&info->texsurface);
        return ret;
    }
    return 1;
}

Sint32 njGetInfoMemory(NJS_TEXINFO *info)
{
    volatile Uint32 type;
    Sint32 category;
    Uint32 format;
    Uint32 t;
    Sint32 width, height;

    t = info->texsurface.Type;
    height = info->texsurface.nHeight;
    width = info->texsurface.nWidth;
    type = t;
    category = t;
    category = (Uint32)category >> 16;
    format = category & 0xff;
    switch (category) {
    case 0xe00:
        if (width == height)
            category = 0x100 | format;
        else
            category = 0x900 | format;
        break;
    case 0xf00:
        category = 0x200;
        category |= format;
        break;
    }
    if (kmCreateTextureSurface(&info->texsurface, width, height, category) != 0) {
        _nj_texerr_.texerr = 6;
        return -6;
    }
    info->texsurface.Type |= type;
    return 1;
}
