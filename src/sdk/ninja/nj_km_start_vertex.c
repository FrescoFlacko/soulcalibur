/* @unit 8c233a68-8c2346cc @shc 5.1r08 -noextra */
typedef unsigned int Uint32;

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

extern NJS_CONTEXT *_nj_current_ctx_;
extern NJS_KMPARAM _nj_parameterkm_;
extern Uint32 _nj_control_3d_flag_;
extern NJS_CONTEXT *_nj_vertex_buffer_;
extern Uint32 _nj_sq_base_;
extern Uint32 *_nj_listtype_;
extern Uint32 _nj_parameter2p_tsp_;
extern Uint32 _nj_parameter2p_tex_;
#include "machine.h"

#define QACR0 (*(Uint32 *)0xff000038)
#define QACR1 (*(Uint32 *)0xff00003c)

#define SQ_BEGIN(p, n)                     \
    p = (Uint32 *)_nj_parameterkm_.l##n;   \
    _nj_sq_base_ = (Uint32)p & 0xfc000000; \
    q = ((Uint32)p >> 24) & 0x1c;          \
    QACR0 = q;                             \
    QACR1 = q;                             \
    p = (Uint32 *)(((Uint32)p & 0x3ffffff) | 0xe0000000);
#define SQ_END(p, n) _nj_listtype_ = &_nj_parameterkm_.l##n;
#define PUSH4(p, v) \
    *--p = *v;      \
    v--;            \
    *--p = *v;      \
    v--;            \
    *--p = *v;      \
    v--;            \
    *--p = *v;

void njGetkmPointer(void)
{
    _nj_parameterkm_.pcw = _nj_current_ctx_->pcw;
    _nj_parameterkm_.isp = _nj_current_ctx_->isp;
    _nj_parameterkm_.tsp = _nj_current_ctx_->tsp;
    _nj_parameterkm_.tex = _nj_current_ctx_->tex;
    _nj_parameterkm_.l0 = _nj_vertex_buffer_->l0;
    _nj_parameterkm_.l3 = _nj_vertex_buffer_->l1;
    _nj_parameterkm_.l4 = _nj_vertex_buffer_->l3;
    if (_nj_control_3d_flag_ & 0x4000) {
        _nj_parameterkm_.l1 = _nj_vertex_buffer_->l4;
        _nj_parameterkm_.l2 = _nj_vertex_buffer_->l2;
    } else {
        _nj_parameterkm_.l1 = _nj_vertex_buffer_->l2;
        _nj_parameterkm_.l2 = _nj_vertex_buffer_->l4;
    }
}

void njSetkmPointer(void)
{
    _nj_current_ctx_->pcw = _nj_parameterkm_.pcw;
    _nj_current_ctx_->isp = _nj_parameterkm_.isp;
    _nj_current_ctx_->tsp = _nj_parameterkm_.tsp;
    _nj_current_ctx_->tex = _nj_parameterkm_.tex;
    _nj_vertex_buffer_->l0 = _nj_parameterkm_.l0;
    _nj_vertex_buffer_->l1 = _nj_parameterkm_.l3;
    _nj_vertex_buffer_->l3 = _nj_parameterkm_.l4;
    if (_nj_control_3d_flag_ & 0x4000) {
        _nj_vertex_buffer_->l4 = _nj_parameterkm_.l1;
        _nj_vertex_buffer_->l2 = _nj_parameterkm_.l2;
    } else {
        _nj_vertex_buffer_->l2 = _nj_parameterkm_.l1;
        _nj_vertex_buffer_->l4 = _nj_parameterkm_.l2;
    }
}

Uint32 *njStartVertexNonTexOpaque(void)
{
    register Uint32 *p;
    register Uint32 q;

    SQ_BEGIN(p, 0)
    p += 3;
    *--p = (_nj_parameterkm_.tsp & 0x3efffff) | 0x20080000;
    *--p = _nj_parameterkm_.isp;
    *--p = _nj_parameterkm_.pcw;
    prefetch(p);
    p += 8;
    SQ_END(p, 0)
    return p;
}

Uint32 *njStartVertexNonTexOpaque2p(void)
{
    register Uint32 *p;
    register Uint32 q;
    Uint32 t;

    SQ_BEGIN(p, 0)
    p += 5;
    t = (_nj_parameterkm_.tsp & 0x3efffff) | 0x20080000;
    *--p = t;
    p--;
    *--p = t;
    *--p = _nj_parameterkm_.isp;
    *--p = _nj_parameterkm_.pcw;
    prefetch(p);
    p += 8;
    SQ_END(p, 0)
    return p;
}

Uint32 *njStartVertexNonTexTrans(void)
{
    register Uint32 *p;
    register Uint32 q;

    SQ_BEGIN(p, 1)
    p += 3;
    *--p = _nj_parameterkm_.tsp;
    *--p = _nj_parameterkm_.isp;
    *--p = _nj_parameterkm_.pcw;
    prefetch(p);
    p += 8;
    SQ_END(p, 1)
    return p;
}

Uint32 *njStartVertexNonTexTrans2p(void)
{
    register Uint32 *p;
    register Uint32 q;

    SQ_BEGIN(p, 1)
    p += 5;
    *--p = _nj_parameterkm_.tsp;
    p--;
    *--p = _nj_parameterkm_.tsp;
    *--p = _nj_parameterkm_.isp;
    *--p = _nj_parameterkm_.pcw;
    prefetch(p);
    p += 8;
    SQ_END(p, 1)
    return p;
}

Uint32 *njStartVertexTexOpaque(void)
{
    register Uint32 *p;
    register Uint32 q;

    SQ_BEGIN(p, 0)
    p += 4;
    *--p = _nj_parameterkm_.tex;
    *--p = (_nj_parameterkm_.tsp & 0x3efffff) | 0x20080000;
    *--p = _nj_parameterkm_.isp;
    *--p = _nj_parameterkm_.pcw;
    prefetch(p);
    p += 8;
    SQ_END(p, 0)
    return p;
}

Uint32 *njStartVertexTexOpaque2p(void)
{
    register Uint32 *p;
    register Uint32 q;

    SQ_BEGIN(p, 0)
    p += 6;
    *--p = _nj_parameter2p_tex_;
    *--p = (_nj_parameter2p_tsp_ & 0x3efffff) | 0x20080000;
    *--p = _nj_parameterkm_.tex;
    *--p = (_nj_parameterkm_.tsp & 0x3efffff) | 0x20080000;
    *--p = _nj_parameterkm_.isp;
    *--p = _nj_parameterkm_.pcw;
    prefetch(p);
    p += 8;
    SQ_END(p, 0)
    return p;
}

Uint32 *njStartVertexTexTrans(void)
{
    register Uint32 *p;
    register Uint32 q;

    SQ_BEGIN(p, 1)
    p += 4;
    *--p = _nj_parameterkm_.tex;
    *--p = _nj_parameterkm_.tsp;
    *--p = _nj_parameterkm_.isp;
    *--p = _nj_parameterkm_.pcw;
    prefetch(p);
    p += 8;
    SQ_END(p, 1)
    return p;
}

Uint32 *njStartVertexTexTrans2p(void)
{
    register Uint32 *p;
    register Uint32 q;

    SQ_BEGIN(p, 1)
    p += 6;
    *--p = _nj_parameter2p_tex_;
    *--p = _nj_parameter2p_tsp_;
    *--p = _nj_parameterkm_.tex;
    *--p = _nj_parameterkm_.tsp;
    *--p = _nj_parameterkm_.isp;
    *--p = _nj_parameterkm_.pcw;
    prefetch(p);
    p += 8;
    SQ_END(p, 1)
    return p;
}

Uint32 *njStartVertexTexPunch(void)
{
    register Uint32 *p;
    register Uint32 q;

    SQ_BEGIN(p, 2)
    p += 4;
    *--p = _nj_parameterkm_.tex;
    *--p = (_nj_parameterkm_.tsp & 0x3efffff) | 0x94000000;
    *--p = _nj_parameterkm_.isp;
    *--p = (_nj_parameterkm_.pcw & 0xf8ffffff) | 0x4000000;
    prefetch(p);
    p += 8;
    SQ_END(p, 2)
    return p;
}

Uint32 *njStartVertexTexPunchIntens(Uint32 *a)
{
    register Uint32 *p;
    register Uint32 q;

    SQ_BEGIN(p, 2)
    a += 3;
    p += 8;
    PUSH4(p, a);
    *--p = _nj_parameterkm_.tex;
    *--p = (_nj_parameterkm_.tsp & 0x3efffff) | 0x94000000;
    *--p = _nj_parameterkm_.isp;
    *--p = (_nj_parameterkm_.pcw & 0xf8ffffff) | 0x4000000;
    prefetch(p);
    p += 8;
    SQ_END(p, 2)
    return p;
}

Uint32 *njStartVertexTexPunchIntensH(Uint32 *a, Uint32 *b)
{
    register Uint32 *p;
    register Uint32 q;

    SQ_BEGIN(p, 2)
    a += 3;
    b += 3;
    p += 4;
    *--p = _nj_parameterkm_.tex;
    *--p = (_nj_parameterkm_.tsp & 0x3efffff) | 0x94000000;
    *--p = _nj_parameterkm_.isp;
    *--p = (_nj_parameterkm_.pcw & 0xf8ffffff) | 0x4000000;
    prefetch(p);
    p += 16;
    PUSH4(p, b);
    PUSH4(p, a);
    prefetch(p);
    p += 8;
    SQ_END(p, 2)
    return p;
}

Uint32 *njStartVertexNonTexOpaqueIntens(Uint32 *a)
{
    register Uint32 *p;
    register Uint32 q;

    SQ_BEGIN(p, 0)
    a += 3;
    p += 8;
    PUSH4(p, a);
    p--;
    *--p = (_nj_parameterkm_.tsp & 0x3efffff) | 0x20080000;
    *--p = _nj_parameterkm_.isp;
    *--p = _nj_parameterkm_.pcw;
    prefetch(p);
    p += 8;
    SQ_END(p, 0)
    return p;
}

Uint32 *njStartVertexNonTexOpaqueIntens2p(Uint32 *a, Uint32 *b)
{
    register Uint32 *p;
    register Uint32 q;
    Uint32 t;

    SQ_BEGIN(p, 0)
    a += 3;
    b += 3;
    p += 16;
    PUSH4(p, b);
    PUSH4(p, a);
    prefetch(p);
    p -= 3;
    t = (_nj_parameterkm_.tsp & 0x3efffff) | 0x20080000;
    *--p = t;
    p--;
    *--p = t;
    *--p = _nj_parameterkm_.isp;
    *--p = _nj_parameterkm_.pcw;
    prefetch(p);
    p += 16;
    SQ_END(p, 0)
    return p;
}

Uint32 *njStartVertexNonTexTransIntens(Uint32 *a)
{
    register Uint32 *p;
    register Uint32 q;

    SQ_BEGIN(p, 1)
    a += 3;
    p += 8;
    PUSH4(p, a);
    p--;
    *--p = _nj_parameterkm_.tsp;
    *--p = _nj_parameterkm_.isp;
    *--p = _nj_parameterkm_.pcw;
    prefetch(p);
    p += 8;
    SQ_END(p, 1)
    return p;
}

Uint32 *njStartVertexNonTexTransIntens2p(Uint32 *a, Uint32 *b)
{
    register Uint32 *p;
    register Uint32 q;

    SQ_BEGIN(p, 1)
    a += 3;
    b += 3;
    p += 16;
    PUSH4(p, b);
    PUSH4(p, a);
    prefetch(p);
    p -= 3;
    *--p = _nj_parameterkm_.tsp;
    p--;
    *--p = _nj_parameterkm_.tsp;
    *--p = _nj_parameterkm_.isp;
    *--p = _nj_parameterkm_.pcw;
    prefetch(p);
    p += 16;
    SQ_END(p, 1)
    return p;
}

Uint32 *njStartVertexTexOpaqueIntens(Uint32 *a)
{
    register Uint32 *p;
    register Uint32 q;

    SQ_BEGIN(p, 0)
    a += 3;
    p += 8;
    PUSH4(p, a);
    *--p = _nj_parameterkm_.tex;
    *--p = (_nj_parameterkm_.tsp & 0x3efffff) | 0x20080000;
    *--p = _nj_parameterkm_.isp;
    *--p = _nj_parameterkm_.pcw;
    prefetch(p);
    p += 8;
    SQ_END(p, 0)
    return p;
}

Uint32 *njStartVertexTexOpaqueIntens2p(Uint32 *a, Uint32 *b)
{
    register Uint32 *p;
    register Uint32 q;

    SQ_BEGIN(p, 0)
    a += 3;
    b += 3;
    p += 16;
    PUSH4(p, b);
    PUSH4(p, a);
    prefetch(p);
    p -= 2;
    *--p = _nj_parameter2p_tex_;
    *--p = (_nj_parameter2p_tsp_ & 0x3efffff) | 0x20080000;
    *--p = _nj_parameterkm_.tex;
    *--p = (_nj_parameterkm_.tsp & 0x3efffff) | 0x20080000;
    *--p = _nj_parameterkm_.isp;
    *--p = _nj_parameterkm_.pcw;
    prefetch(p);
    p += 16;
    SQ_END(p, 0)
    return p;
}

Uint32 *njStartVertexTexTransIntens(Uint32 *a)
{
    register Uint32 *p;
    register Uint32 q;

    SQ_BEGIN(p, 1)
    a += 3;
    p += 8;
    PUSH4(p, a);
    *--p = _nj_parameterkm_.tex;
    *--p = _nj_parameterkm_.tsp;
    *--p = _nj_parameterkm_.isp;
    *--p = _nj_parameterkm_.pcw;
    prefetch(p);
    p += 8;
    SQ_END(p, 1)
    return p;
}

Uint32 *njStartVertexTexTransIntens2p(Uint32 *a, Uint32 *b)
{
    register Uint32 *p;
    register Uint32 q;

    SQ_BEGIN(p, 1)
    a += 3;
    b += 3;
    p += 16;
    PUSH4(p, b);
    PUSH4(p, a);
    prefetch(p);
    p -= 2;
    *--p = _nj_parameter2p_tex_;
    *--p = _nj_parameter2p_tsp_;
    *--p = _nj_parameterkm_.tex;
    *--p = _nj_parameterkm_.tsp;
    *--p = _nj_parameterkm_.isp;
    *--p = _nj_parameterkm_.pcw;
    prefetch(p);
    p += 16;
    SQ_END(p, 1)
    return p;
}

Uint32 *njStartVertexTexOpaqueIntensH(Uint32 *a, Uint32 *b)
{
    register Uint32 *p;
    register Uint32 q;

    SQ_BEGIN(p, 0)
    a += 3;
    b += 3;
    p += 4;
    *--p = _nj_parameterkm_.tex;
    *--p = (_nj_parameterkm_.tsp & 0x3efffff) | 0x20080000;
    *--p = _nj_parameterkm_.isp;
    *--p = _nj_parameterkm_.pcw;
    prefetch(p);
    p += 16;
    PUSH4(p, b);
    PUSH4(p, a);
    prefetch(p);
    p += 8;
    SQ_END(p, 0)
    return p;
}

Uint32 *njStartVertexTexTransIntensH(Uint32 *a, Uint32 *b)
{
    register Uint32 *p;
    register Uint32 q;

    SQ_BEGIN(p, 1)
    a += 3;
    b += 3;
    p += 4;
    *--p = _nj_parameterkm_.tex;
    *--p = _nj_parameterkm_.tsp;
    *--p = _nj_parameterkm_.isp;
    *--p = _nj_parameterkm_.pcw;
    prefetch(p);
    p += 16;
    PUSH4(p, b);
    PUSH4(p, a);
    prefetch(p);
    p += 8;
    SQ_END(p, 1)
    return p;
}

Uint32 *njStartVertexNonTexSpriteOpaque(Uint32 v)
{
    register Uint32 *p;
    register Uint32 q;

    SQ_BEGIN(p, 0)
    p += 5;
    *--p = v;
    p--;
    *--p = (_nj_parameterkm_.tsp & 0x3efffff) | 0x20080000;
    *--p = _nj_parameterkm_.isp;
    *--p = (_nj_parameterkm_.pcw & 0x30080) | 0xa0800000;
    prefetch(p);
    p += 8;
    SQ_END(p, 0)
    return p;
}

Uint32 *njStartVertexTexSpriteOpaque(Uint32 v)
{
    register Uint32 *p;
    register Uint32 q;

    SQ_BEGIN(p, 0)
    p += 5;
    *--p = v;
    *--p = _nj_parameterkm_.tex;
    *--p = (_nj_parameterkm_.tsp & 0x3efffff) | 0x20080000;
    *--p = _nj_parameterkm_.isp;
    *--p = (_nj_parameterkm_.pcw & 0x30080) | 0xa0800009;
    prefetch(p);
    p += 8;
    SQ_END(p, 0)
    return p;
}

Uint32 *njStartVertexTexSpriteTrans(Uint32 v)
{
    register Uint32 *p;
    register Uint32 q;

    SQ_BEGIN(p, 1)
    p += 5;
    *--p = v;
    *--p = _nj_parameterkm_.tex;
    *--p = (_nj_parameterkm_.tsp & 0xfff7ffff) | 0x100000;
    *--p = _nj_parameterkm_.isp;
    *--p = (_nj_parameterkm_.pcw & 0x30080) | 0xa2800009;
    prefetch(p);
    p += 8;
    SQ_END(p, 1)
    return p;
}

Uint32 *njStartModifier(void)
{
    register Uint32 *p;
    register Uint32 q;

    SQ_BEGIN(p, 3)
    p += 2;
    *--p = 0;
    *--p = (_nj_parameterkm_.pcw & 0x30000) | 0x81000000;
    prefetch(p);
    p += 8;
    SQ_END(p, 3)
    return p;
}

Uint32 *njStartTransModifier(void)
{
    register Uint32 *p;
    register Uint32 q;

    SQ_BEGIN(p, 4)
    p += 2;
    *--p = 0;
    *--p = (_nj_parameterkm_.pcw & 0x30000) | 0x81000000;
    prefetch(p);
    p += 8;
    SQ_END(p, 4)
    return p;
}

Uint32 *njEndModifier(Uint32 *p)
{
    p += 2;
    *--p = 0x20000000;
    *--p = (_nj_parameterkm_.pcw & 0x30000) | 0x81000040;
    prefetch(p);
    p += 8;
    return p;
}

Uint32 *njEndModifierClip(Uint32 *p)
{
    p += 2;
    *--p = 0x40000000;
    *--p = (_nj_parameterkm_.pcw & 0x30000) | 0x81000040;
    prefetch(p);
    p += 8;
    return p;
}

void njEndVertex(Uint32 p)
{
    *_nj_listtype_ = (p & 0x3ffffff) | _nj_sq_base_;
}
