/* @unit 8c243bea-8c243e90 @fill 00 @shc 5.1r08 -noextra */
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

extern Uint32 _nj_ImageByteSize[];
extern Uint32 _nj_SVQIndexSize[];
extern Uint32 _nj_SVQIndexSizeM[];

Sint32 njCreateTextureSurface(NJS_TEXSURFACE *surface, Sint32 width, Sint32 height, Uint32 type)
{
    Uint32 category, format;
    Sint32 mode;
    Sint32 index;
    Sint32 size;

    category = type & 0xff00;
    format = type & 0xff;
    switch (category) {
    case 0x100:
    case 0xd00:
        surface->fSurfaceFlags = 4;
        mode = 0;
        break;
    case 0x200:
        surface->fSurfaceFlags = 5;
        mode = 1;
        break;
    case 0x300:
        surface->fSurfaceFlags = 8;
        mode = 2;
        break;
    case 0x1000:
        surface->fSurfaceFlags = 8;
        mode = 3;
        break;
    case 0x400:
        surface->fSurfaceFlags = 9;
        mode = 4;
        break;
    case 0x1100:
        surface->fSurfaceFlags = 9;
        mode = 5;
        break;
    case 0x500:
        surface->fSurfaceFlags = 0x20;
        surface->PixelFormat = 0x28000000;
        mode = 6;
        break;
    case 0x600:
        surface->fSurfaceFlags = 0x21;
        surface->PixelFormat = 0x28000000;
        mode = 7;
        break;
    case 0x700:
        surface->fSurfaceFlags = 0x20;
        surface->PixelFormat = 0x30000000;
        mode = 8;
        break;
    case 0x800:
        surface->fSurfaceFlags = 0x21;
        surface->PixelFormat = 0x30000000;
        mode = 9;
        break;
    case 0x900:
        surface->fSurfaceFlags = 0;
        mode = 0;
        break;
    case 0xb00:
        surface->fSurfaceFlags = 0x10;
        mode = 0;
        break;
    default:
        return -1;
    }
    if (!(surface->fSurfaceFlags & 0x20)) {
        switch (format) {
        case 0:
            surface->PixelFormat = 0;
            break;
        case 1:
            surface->PixelFormat = 0x08000000;
            break;
        case 2:
            surface->PixelFormat = 0x10000000;
            break;
        case 3:
            surface->PixelFormat = 0x18000000;
            break;
        case 4:
            surface->PixelFormat = 0x20000000;
            break;
        default:
            return -1;
        }
    }
    switch (width) {
    case 8:
        index = 7;
        break;
    case 16:
        index = 6;
        break;
    case 32:
        index = 5;
        break;
    case 64:
        index = 4;
        break;
    case 128:
        index = 3;
        break;
    case 256:
        index = 2;
        break;
    case 512:
        index = 1;
        break;
    case 1024:
        index = 0;
        break;
    default:
        return -1;
    }
    switch (height) {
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
        return -1;
    }
    surface->Type = type << 16;
    surface->nWidth = width;
    surface->nHeight = height;
    switch (mode) {
    case 0:
        surface->TextureSize = width * height * 2;
        break;
    case 1:
        surface->TextureSize = _nj_ImageByteSize[index];
        break;
    case 2:
        surface->TextureSize = ((width * height) >> 2) + 2048;
        break;
    case 3:
        surface->TextureSize = ((width * height) >> 2) + _nj_SVQIndexSize[index];
        break;
    case 4:
        surface->TextureSize = ((_nj_ImageByteSize[index] + 4) >> 3) + 2048;
        break;
    case 5:
        surface->TextureSize = ((_nj_ImageByteSize[index] + 4) >> 3) + _nj_SVQIndexSizeM[index];
        break;
    case 6:
        surface->TextureSize = (width * height) >> 1;
        break;
    case 7:
        surface->TextureSize = (_nj_ImageByteSize[index] + 4) >> 2;
        break;
    case 8:
        surface->TextureSize = width * height;
        break;
    case 9:
        surface->TextureSize = (_nj_ImageByteSize[index] + 4) >> 1;
        break;
    }
    return 1;
}
