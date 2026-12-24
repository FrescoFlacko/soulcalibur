/* @unit 8c243818-8c243a60 @shc 5.1r08 -noextra */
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

extern NJS_TEXMEMLIST *_nj_texmemlist;
extern Uint32 _nj_texmemsize;
extern Uint32 g_nj_tex_memlist_index;
extern Uint32 _nj_tex_count;

void njInitTexMemList(NJS_TEXMEMLIST *list, Uint32 max)
{
    Uint32 i;

    _nj_texmemlist = list;
    _nj_texmemsize = max;
    for (i = 0; i < _nj_texmemsize; i++) {
        _nj_texmemlist[i].globalIndex = -1;
        _nj_texmemlist[i].bank = -1;
        _nj_texmemlist[i].count = 0;
    }
    g_nj_tex_memlist_index = 0;
    _nj_tex_count = 0;
}

void njEntryTexMemList(NJS_TEXMEMLIST **out, NJS_TEXINFO *info, Uint32 globalIndex, Uint32 flag,
                       Uint32 bank)
{
    Uint32 i;

    if (_nj_texmemlist[g_nj_tex_memlist_index].globalIndex == -1) {
        i = g_nj_tex_memlist_index;
    } else {
        for (i = 0; i < _nj_texmemsize; i++) {
            if (_nj_texmemlist[i].globalIndex == -1)
                break;
        }
    }
    if (i != _nj_texmemsize - 1)
        g_nj_tex_memlist_index = i + 1;
    else
        g_nj_tex_memlist_index = 0;
    *out = &_nj_texmemlist[i];
    _nj_texmemlist[i].texinfo.texsurface.Type = info->texsurface.Type;
    _nj_texmemlist[i].texinfo.texsurface.BitDepth = info->texsurface.BitDepth;
    _nj_texmemlist[i].texinfo.texsurface.PixelFormat = info->texsurface.PixelFormat;
    _nj_texmemlist[i].texinfo.texsurface.nWidth = info->texsurface.nWidth;
    _nj_texmemlist[i].texinfo.texsurface.nHeight = info->texsurface.nHeight;
    _nj_texmemlist[i].texinfo.texsurface.TextureSize = info->texsurface.TextureSize;
    _nj_texmemlist[i].texinfo.texsurface.fSurfaceFlags = info->texsurface.fSurfaceFlags;
    _nj_texmemlist[i].texinfo.texsurface.pSurface = info->texsurface.pSurface;
    _nj_texmemlist[i].texinfo.texaddr = info->texaddr;
    _nj_texmemlist[i].globalIndex = globalIndex;
    _nj_texmemlist[i].bank = bank;
    _nj_texmemlist[i].texflag = flag;
    if (flag & 6)
        _nj_texmemlist[i].count = 1;
    else
        _nj_texmemlist[i].count = 0;
    if (_nj_tex_count <= i)
        _nj_tex_count++;
}

void njFreeTexMemList(NJS_TEXMEMLIST *list)
{
    Uint32 n;
    Uint32 v = -1;

    list->globalIndex = v;
    list->bank = v;
    v = 0;
    list->texinfo.texaddr = (void *)v;
    list->texinfo.texsurface.Type = 0;
    list->texinfo.texsurface.BitDepth = 0;
    list->texinfo.texsurface.PixelFormat = 0;
    list->texinfo.texsurface.nWidth = 0;
    list->texinfo.texsurface.nHeight = 0;
    list->texinfo.texsurface.TextureSize = 0;
    list->texinfo.texsurface.fSurfaceFlags = 0;
    list->texinfo.texsurface.pSurface = 0;
    list->texflag = 0;
    list->count = 0;
    n = ((Uint32)list - (Uint32)_nj_texmemlist) / sizeof(NJS_TEXMEMLIST);
    if ((Sint32)_nj_tex_count > 0 && n == _nj_tex_count - 1) {
        while ((Sint32)_nj_tex_count > 0 && _nj_texmemlist[_nj_tex_count - 1].globalIndex == -1)
            _nj_tex_count--;
    }
    list = (NJS_TEXMEMLIST *)(_nj_tex_count - 1);
    if (g_nj_tex_memlist_index > (Uint32)list)
        g_nj_tex_memlist_index = (Uint32)list;
    else
        g_nj_tex_memlist_index = 0;
}

Sint32 njSearchTexList(NJS_TEXMEMLIST *list, Uint32 max, Uint32 globalIndex)
{
    Uint32 i;

    if (list == 0)
        return -1;
    for (i = 0; i < max; i++) {
        if (list[i].globalIndex == globalIndex)
            return i;
    }
    return -1;
}

Sint32 njSearchTexList2(NJS_TEXMEMLIST *list, Uint32 max, NJS_TEXMEMLIST *p)
{
    Uint32 n;
    Uint32 rem;
    Uint32 size;

    if (p == 0)
        return -1;
    if (list == 0)
        return -1;
    size = 68;
    n = (Uint32)p - (Uint32)list;
    rem = n % size;
    if (rem != 0)
        return -1;
    n = n / size;
    if (n >= max)
        return -1;
    return n;
}
