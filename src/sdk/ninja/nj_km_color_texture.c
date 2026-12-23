/* @unit 8c2346cc-8c2349c0 @shc 5.1r08 -noextra */
typedef int Sint32;
typedef unsigned int Uint32;
typedef unsigned short Uint16;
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
    Uint32 l0;
    Uint32 l1;
    Uint32 l2;
    Uint32 l3;
    Uint32 l4;
    Uint32 pad14[31];
    Uint32 pcw;
    Uint32 isp;
    Uint32 tsp;
    Uint32 tex;
} NJS_CONTEXT;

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
extern Uint32 _nj_parameterkm_tsp_;
extern Uint32 _nj_parameter2p_tsp_;
extern Uint32 _nj_parameter2p_tex_;
extern Uint32 *_nj_color_mode_;
extern NJS_TEXLIST *_nj_current_texlist;
extern Uint32 _nj_texglobal_color_;
extern Uint32 _nj_current_texture;
extern Uint32 _nj_current_texture_bank;
extern Uint32 _nj_texmemsize;
extern NJS_TEXMEMLIST *_nj_texmemlist;
extern Sint32 njSearchTexList();
#include "machine.h"

#define QACR0 (*(Uint32 *)0xff000038)
#define QACR1 (*(Uint32 *)0xff00003c)

void njSetkmColorMode(Uint32 mode)
{
    register Uint32 pcw, isp, tsp;


    pcw = _nj_parameterkm_.pcw;
    isp = _nj_parameterkm_.isp;
    tsp = _nj_parameterkm_.tsp;
    pcw &= 0xfdffff00;
    tsp &= 0xffe7ffff;
    pcw |= mode & 0x20000ff;
    tsp |= mode & 0x180000;
    if (_nj_control_3d_flag_ & 0x400)
        pcw |= 0x80;
    else if ((_nj_control_3d_flag_ & 0x1000) && !(mode & 0x2100000))
        pcw |= 0x80;
    else
        pcw &= ~0x80;
    _nj_parameterkm_.pcw = pcw;
    _nj_parameterkm_.isp = isp;
    _nj_parameterkm_.tsp = tsp;
    *_nj_color_mode_ = mode;
}

void njSetkmColorMode2p(Uint32 mode)
{
    register Uint32 pcw, isp, tsp;

    pcw = _nj_parameterkm_.pcw & 0xfdffff00;
    isp = _nj_parameterkm_.isp;
    tsp = _nj_parameterkm_.tsp & 0xffe7ffff;
    pcw |= mode & 0x20000ff;
    tsp |= mode & 0x180000;
    pcw |= 0xc0;
    _nj_parameterkm_.pcw = pcw;
    _nj_parameterkm_.isp = isp;
    _nj_parameterkm_.tsp = tsp;
    *_nj_color_mode_ = mode;
}

Sint32 njSetkmTextureNum(Uint32 n)
{
    NJS_TEXMEMLIST *t;
    register Uint32 v;
    register NJS_TEXNAME *tn;
    register NJS_TEXLIST *tl;

    t = (NJS_TEXMEMLIST *)_nj_current_texlist->textures[n].texaddr;
    if (t->globalIndex != _nj_current_texture || _nj_current_texture_bank != t->bank) {
        _nj_current_texture = t->globalIndex;
        _nj_current_texture_bank = t->bank;
        v = _nj_parameterkm_.tsp;
        v &= 0xffffffc0;
        v |= t->tspparambuffer & 0x3f;
        _nj_parameterkm_.tsp = v;
        v = t->texparambuffer;
        if ((v & 0x1fffff) > 0x100000)
            return -1;
        _nj_parameterkm_.tex = v;
        _nj_texglobal_color_ = t->Type >> 16;
    }
    return _nj_texglobal_color_;
}

Sint32 njSetkmTextureNum2p(Uint32 n)
{
    NJS_TEXMEMLIST *t;
    Uint32 v;

    t = (NJS_TEXMEMLIST *)_nj_current_texlist->textures[n].texaddr;
    v = _nj_parameterkm_tsp_;
    v &= 0xffffffc0;
    v |= t->tspparambuffer & 0x3f;
    _nj_parameter2p_tsp_ = v;
    v = t->texparambuffer;
    if ((v & 0x1fffff) > 0x100000)
        return -1;
    _nj_parameter2p_tex_ = v;
    _nj_texglobal_color_ = t->Type >> 16;
    return _nj_texglobal_color_;
}

Sint32 njSetkmTextureNumG(Uint32 globalIndex)
{
    Sint32 changed = 0;
    register Sint32 i;
    NJS_TEXMEMLIST *tex;
    register Uint32 tsp;
    Uint32 texture;

    if (globalIndex != _nj_current_texture) {
        changed = 1;
        njSearchTexList(_nj_texmemlist, _nj_texmemsize, globalIndex);
    } else {
        i = njSearchTexList(_nj_texmemlist, _nj_texmemsize, globalIndex);
        i++;
        i--;
        if (_nj_current_texture_bank != _nj_texmemlist[i].bank) {
            changed = 1;
        }
    }
    if (changed) {
        i = njSearchTexList(_nj_texmemlist, _nj_texmemsize, globalIndex);
        tex = &_nj_texmemlist[i];
        _nj_current_texture = globalIndex;
        _nj_current_texture_bank = tex->bank;
        tsp = _nj_parameterkm_.tsp;
        if (0) { /* SHC regalloc barrier */
            if (globalIndex) {
            }
        }
        tsp &= ~0x3f;
        tsp |= tex->tspparambuffer & 0x3f;
        _nj_parameterkm_.tsp = tsp;
        texture = tex->texparambuffer;
        if ((texture & 0x1fffff) > 0x100000)
            return -1;
        _nj_parameterkm_.tex = texture;
        _nj_texglobal_color_ = tex->Type >> 16;
    }
    return _nj_texglobal_color_;
}

Sint32 njSetkmTextureMemList(Uint32 n)
{
    register Uint32 v;

    _nj_current_texture = _nj_texmemlist[n].globalIndex;
    _nj_current_texture_bank = _nj_texmemlist[n].bank;
    v = _nj_parameterkm_.tsp;
    v &= 0xffffffc0;
    v |= _nj_texmemlist[n].tspparambuffer & 0x3f;
    _nj_parameterkm_.tsp = v;
    v = _nj_texmemlist[n].texparambuffer;
    if ((v & 0x1fffff) > 0x100000)
        return -1;
    _nj_parameterkm_.tex = v;
    _nj_texglobal_color_ = _nj_texmemlist[n].Type >> 16;
    return _nj_texglobal_color_;
}

void njSetkmModelAttr(Uint32 attr)
{
    register Uint32 tsp;

    tsp = _nj_parameterkm_.tsp & 0x3f800ff;
    tsp |= attr & 0xfc07ff00;
    _nj_parameterkm_.tsp = tsp;
}

void njZBufferkmMode(Sint32 mode)
{
    switch (mode) {
    case 1:
        _nj_parameterkm_.isp &= 0xfbffffff;
        break;
    case 0:
        _nj_parameterkm_.isp |= 0x4000000;
        break;
    }
}

