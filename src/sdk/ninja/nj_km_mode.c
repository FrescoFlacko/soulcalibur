/* @unit 8c2349c0-8c234c20 @shc 5.1r08 -noextra */
typedef int Sint32;
typedef unsigned int Uint32;
typedef short Sint16;

typedef struct {
    Uint32 pcw;
    Uint32 isp;
    Uint32 tsp;
    Uint32 tex;
    Uint32 l0;
    Uint32 l1;
    Uint32 l2;
    Uint32 l3;
    Uint32 l4;
} NJS_KMPARAM;

typedef struct {
    Uint32 globalIndex;
    Uint32 bank;
    Uint32 tspparambuffer;
    Uint32 texparambuffer;
    Uint32 texflag;
    Uint32 texaddr;
    Uint32 Type;
    Uint32 pad1c[9];
    Sint16 count;
    Sint16 dummy;
} NJS_TEXMEMLIST;

typedef struct {
    void *filename;
    Uint32 attr;
    Uint32 texaddr;
} NJS_TEXNAME;

typedef struct {
    NJS_TEXNAME *textures;
    Uint32 nbTexture;
} NJS_TEXLIST;

extern NJS_KMPARAM _nj_parameterkm_;
extern Uint32 _nj_control_3d_flag_;
extern NJS_TEXLIST *_nj_current_texlist;
extern Uint32 _nj_texglobal_color_;
extern Uint32 _nj_current_texture;
extern Uint32 _nj_current_texture_bank;
extern Uint32 _nj_cnk_blend_mode_;
extern void kmySetCullingValue();
#include "machine.h"

void njMipmapkmAdjust(Uint32 mode)
{
    _nj_parameterkm_.tsp = (_nj_parameterkm_.tsp & 0xfffff0ff) | mode;
}

void njTextureFilterkmMode(Uint32 mode)
{
    _nj_parameterkm_.tsp = (_nj_parameterkm_.tsp & 0xffff9fff) | mode;
}

void njSuperSamplekmMode(Sint32 mode)
{
    switch (mode) {
    case 1:
        _nj_parameterkm_.tsp |= 0x1000;
        break;
    case 0:
        _nj_parameterkm_.tsp &= 0xffffefff;
        break;
    }
}

void njTextureClampkmMode(Uint32 mode)
{
    _nj_parameterkm_.tsp = (_nj_parameterkm_.tsp & 0xfffe7fff) | mode;
}

void njTextureFlipkmMode(Uint32 mode)
{
    _nj_parameterkm_.tsp = (_nj_parameterkm_.tsp & 0xfff9ffff) | mode;
}

void njkmPolygonCullingSize(float size)
{
    kmySetCullingValue(size);
}

void njPolygonCullingkmMode(Uint32 mode)
{
    _nj_parameterkm_.isp = (_nj_parameterkm_.isp & 0xe7ffffff) | mode;
}

void njColorBlendingkmMode(Sint32 target, Uint32 mode)
{
    register Uint32 tsp;

    tsp = _nj_parameterkm_.tsp;
    if (mode & 1) {
        tsp &= 0x3ffffff;
        tsp |= mode;
        *(volatile Uint32 *)&_nj_parameterkm_.tsp = tsp;
    } else {
        if (target == 0) {
            tsp &= 0x1fffffff;
            tsp |= mode & 0xe0000000;
        } else {
            tsp &= 0xe3ffffff;
            tsp |= mode & 0x1c000000;
        }
        _nj_parameterkm_.tsp = tsp;
    }
}

void njSpecularkmMode(Sint32 mode)
{
    switch (mode) {
    case 1:
        _nj_parameterkm_.pcw |= 4;
        break;
    case 0:
        _nj_parameterkm_.pcw &= ~4;
        break;
    }
}

void njAlphakmMode(Sint32 mode)
{
    switch (mode) {
    case 1:
        _nj_parameterkm_.tsp |= 0x100000;
        break;
    case 0:
        _nj_parameterkm_.tsp &= 0xffefffff;
        break;
    }
}

void njIgnoreTextureAlphakmMode(Sint32 mode)
{
    switch (mode) {
    case 1:
        _nj_parameterkm_.tsp |= 0x80000;
        break;
    case 0:
        _nj_parameterkm_.tsp &= 0xfff7ffff;
        break;
    }
}

void njTextureShadingkmMode(Uint32 mode)
{
    _nj_parameterkm_.tsp = (_nj_parameterkm_.tsp & 0xffffff3f) | mode;
}

Sint32 njSetkmCnkTextureNum(Uint32 blend, Uint32 n)
{
    NJS_TEXMEMLIST *t;
    register Uint32 tsp;

    t = (NJS_TEXMEMLIST *)_nj_current_texlist->textures[n & 0xffff1fff].texaddr;
    if (t->globalIndex != _nj_current_texture || _nj_current_texture_bank != t->bank) {
        _nj_current_texture = t->globalIndex;
        _nj_current_texture_bank = t->bank;
        tsp = _nj_parameterkm_.tsp;
        tsp &= 0xffffffc0;
        tsp |= t->tspparambuffer & 0x3f;
        _nj_parameterkm_.tsp = tsp;
        _nj_parameterkm_.tex = t->texparambuffer;
        _nj_texglobal_color_ = t->Type >> 16;
    }
    tsp = _nj_parameterkm_.tsp & 0xfff820ff;
    tsp |= (blend & 0xf000) << 3;
    tsp |= blend & 0xf00;
    tsp |= (n & 0x2000) >> 1;
    tsp |= (n & 0x4000) >> 1;
    _nj_parameterkm_.tsp = tsp;
    return _nj_texglobal_color_;
}

void njSetkmCnkBlendMode(Uint32 mode)
{
    Uint32 tsp;

    tsp = _nj_parameterkm_.tsp & 0x3ffffff;
    if (_nj_control_3d_flag_ & 0x8000)
        mode = _nj_cnk_blend_mode_;
    tsp |= (mode << 18) & 0xfc000000;
    _nj_parameterkm_.tsp = tsp;
}

void njSetCnkBlendMode(Uint32 mode)
{
    _nj_cnk_blend_mode_ = mode;
}

void njSetkmCellBlendMode(Uint32 mode)
{
    Uint32 tsp;

    tsp = _nj_parameterkm_.tsp & 0x3ffffff;
    tsp |= (mode << 18) & 0xfc000000;
    _nj_parameterkm_.tsp = tsp;
}
