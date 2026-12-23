/* @unit 8c2453a0-8c2455ac @shc 5.1r08 -noextra */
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
    Sint32 n;
    Sint32 globalIndex;
    Sint32 texerr;
    Sint32 gdferr;
    Sint32 gdstat;
} NJS_TEXERRSTAT;

extern NJS_TEXERRSTAT _nj_texerr_;
extern Sint32 njTexFread();
extern void njTexFseek();
extern Sint32 kmCreateTextureSurface();
extern Sint32 njCreateTextureSurface();

typedef struct {
    Uint32 size;
    Uint32 type;
    Uint16 width;
    Uint16 height;
} NJS_PVRHEAD;

Sint32 _njLoadPvrHeader(Uint32 *width, Uint32 *height, Uint32 *type, Uint32 *size)
{
    volatile Uint32 id;
    volatile Sint32 len;
    volatile NJS_PVRHEAD hdr;

    do {
        if (njTexFread(&id, 4) < 0)
            return -1;
        switch (id) {
        case 0x54525650:
            if (njTexFread(&hdr, 12) < 0)
                return -1;
            break;
        default:
            if (njTexFread(&len, 4) < 0)
                return -1;
            njTexFseek(len, 1);
            break;
        }
    } while (id != 0x54525650);
    *size = hdr.size;
    *width = hdr.width;
    switch (*width) {
    case 8:
    case 16:
    case 32:
    case 64:
    case 128:
    case 256:
    case 512:
    case 1024:
        break;
    default:
        _nj_texerr_.texerr = 4;
        return -4;
    }
    *height = hdr.height;
    switch (*height) {
    case 8:
    case 16:
    case 32:
    case 64:
    case 128:
    case 256:
    case 512:
    case 1024:
        break;
    default:
        _nj_texerr_.texerr = 4;
        return -4;
    }
    *type = hdr.type;
    return 1;
}

Sint32 njGetSurfacePvr(NJS_TEXINFO *info, Uint32 attr, Uint32 *size)
{
    Uint32 type;
    Uint32 width;
    Uint32 height;
    Sint32 ret;

    if ((ret = _njLoadPvrHeader(&width, &height, &type, size)) < 0)
        return ret;
    if (type == 0xe00) {
        if (attr & 0x400000)
            type = (type & 0xff) | 0xf00;
    }
    if (kmCreateTextureSurface(&info->texsurface, width, height, type) != 0) {
        _nj_texerr_.texerr = 6;
        return -6;
    }
    info->texsurface.Type |= ((type << 16) & 0xffff0000) | (info->texsurface.Type & 0xffff);
    return 1;
}

Sint32 njGetInfoPvr(NJS_TEXINFO *info, Uint32 attr, Uint32 *size)
{
    Uint32 type;
    Uint32 width;
    Uint32 height;
    Sint32 ret;

    if ((ret = _njLoadPvrHeader(&width, &height, &type, size)) < 0)
        return ret;
    if (type == 0xe00) {
        if (attr & 0x400000)
            type = (type & 0xff) | 0xf00;
    }
    if (njCreateTextureSurface(&info->texsurface, width, height, type) != 1) {
        _nj_texerr_.texerr = 6;
        return -6;
    }
    return 1;
}
