/* @unit 8c22284c-8c222ecc @shc 5.1r08 -noextra */
typedef int Sint32;
typedef unsigned int Uint32;
typedef unsigned char Uint8;
typedef float Float;

typedef struct {
    Float dist;
    Float w;
    Float h;
    Float cx;
    Float cy;
} NJS_SCREEN;

typedef struct {
    Float x;
    Float y;
} NJS_POINT2;

typedef struct {
    Uint32 op;
    Uint32 om;
    Uint32 tp;
    Uint32 tm;
    Uint32 pt;
} NJS_VERTEXBUFFER;

typedef struct {
    Uint32 RenderState;
    Sint32 pad04[17];
    Sint32 bIgnoreTextureAlpha;
    Sint32 pad4c[5];
    Sint32 TextureShadingMode;
    Sint32 bColorClamp;
    Sint32 pad68[21];
    Sint32 UserClipMode;
} KMVERTEXCONTEXT;

typedef struct {
    Uint32 reserved00[3];
    Uint32 vsync0;
    Uint32 reserved10;
    Uint32 vsync1;
    Uint32 reserved18[6];
    Uint32 addr0;
    Uint32 addr1;
    Uint32 reserved38[18];
    Uint32 metrics80[5];
    Uint32 metrics94[5];
    Uint32 count0;
    Uint32 count1;
    Uint32 reservedb0[6];
} KMSYSTEMMETRICS;

typedef struct {
    Uint32 cur;
    Uint32 last;
    Uint32 peak;
    Uint32 info0[5];
    Uint32 info1[5];
    Uint32 time0;
    Uint32 time1;
    Sint32 op;
    Sint32 om;
    Sint32 tp;
    Sint32 tm;
    Sint32 pt;
} NJS_SYSTEMINFO;

extern KMVERTEXCONTEXT *_nj_current_ctx_;
extern Uint32 _nj_vertex_2v_type_;
extern Sint32 _nj_vertex_buffer_op_;
extern Sint32 _nj_vertex_buffer_om_;
extern Sint32 _nj_vertex_buffer_tp_;
extern Sint32 _nj_vertex_buffer_tm_;
extern Sint32 _nj_vertex_buffer_pt_;
extern NJS_VERTEXBUFFER *_nj_vertex_buffer_;
extern NJS_POINT2 g_nj_user_clip_points[2];
extern NJS_POINT2 _nj_2d_clip_[2];
extern NJS_SCREEN _nj_screen_;
extern Uint32 _nj_frame_addr_0_;
extern Uint32 _nj_frame_addr_1_;
extern Uint32 _nj_start_vertex_op;
extern Uint32 _nj_start_vertex_om;
extern Uint32 _nj_start_vertex_tp;
extern Uint32 _nj_start_vertex_tm;
extern Uint32 _nj_start_vertex_pt;
extern Uint32 _nj_waitvsync_count;
extern Uint32 *njStartVertexNonTexOpaque();
extern Uint32 *njStartVertexNonTexTrans();
typedef union {
    Uint32 dwPacked;
    struct {
        Uint8 bBlue;
        Uint8 bGreen;
        Uint8 bRed;
        Uint8 bAlpha;
    } byte;
} KMPACKEDARGB;

extern void kmSetColorClampValue(KMPACKEDARGB, KMPACKEDARGB);
extern void kmSetBorderColor(KMPACKEDARGB);

void njIgnoreTextureAlphaMode(Sint32 mode)
{
    _nj_current_ctx_->RenderState = 0x800;
    switch (mode) {
    case 1:
        _nj_current_ctx_->bIgnoreTextureAlpha = 1;
        break;
    case 0:
        _nj_current_ctx_->bIgnoreTextureAlpha = 0;
        break;
    }
    kmProcessVertexRenderState(_nj_current_ctx_);
    kmSetVertexRenderState(_nj_current_ctx_);
}

void njTextureShadingMode(Sint32 mode)
{
    _nj_current_ctx_->RenderState = 0x20000;
    switch (mode) {
    case 3:
        _nj_current_ctx_->TextureShadingMode = 0;
        break;
    case 0:
        _nj_current_ctx_->TextureShadingMode = 1;
        break;
    case 1:
        _nj_current_ctx_->TextureShadingMode = 2;
        break;
    case 2:
        _nj_current_ctx_->TextureShadingMode = 3;
        break;
    }
    kmProcessVertexRenderState(_nj_current_ctx_);
    kmSetVertexRenderState(_nj_current_ctx_);
}

void njSetCheapShadowMode(void)
{
    kmSetCheapShadowMode();
}

#define CLIP(n, type, r)                                                                         \
    if (n)                                                                                       \
    kmSetUserClipping(&_nj_vertex_buffer_, type, (Sint32)r[0].x, (Sint32)r[0].y, (Sint32)r[1].x, \
                      (Sint32)r[1].y)

void njUserClipping(Uint32 mode, NJS_POINT2 *p)
{
    Uint32 type;
    NJS_POINT2 *d;
    Uint32 *p2;

    type = _nj_vertex_2v_type_;
    if (type == 1) {
        njGetkmPointer();
        njSetkmColorMode(0x80012);
        p2 = njStartVertexNonTexOpaque();
        njEndVertex(p2);
        njSetkmPointer();
    } else if (type == 2) {
        njGetkmPointer();
        njSetkmColorMode(0x2100012);
        p2 = njStartVertexNonTexTrans();
        njEndVertex(p2);
        njSetkmPointer();
    }
    CLIP(_nj_vertex_buffer_op_, 0, g_nj_user_clip_points);
    CLIP(_nj_vertex_buffer_om_, 1, g_nj_user_clip_points);
    CLIP(_nj_vertex_buffer_tp_, 2, g_nj_user_clip_points);
    CLIP(_nj_vertex_buffer_tm_, 3, g_nj_user_clip_points);
    CLIP(_nj_vertex_buffer_pt_, 4, g_nj_user_clip_points);
    _nj_current_ctx_->RenderState = 0x10000000;
    _nj_current_ctx_->UserClipMode = mode;
    kmProcessVertexRenderState(_nj_current_ctx_);
    kmSetVertexRenderState(_nj_current_ctx_);
    CLIP(_nj_vertex_buffer_op_, 0, p);
    CLIP(_nj_vertex_buffer_om_, 1, p);
    CLIP(_nj_vertex_buffer_tp_, 2, p);
    CLIP(_nj_vertex_buffer_tm_, 3, p);
    CLIP(_nj_vertex_buffer_pt_, 4, p);
    g_nj_user_clip_points[0] = p[0];
    g_nj_user_clip_points[1] = p[1];
    if (mode == 2) {
        _nj_2d_clip_[0].x = p[0].x * 32.0f;
        _nj_2d_clip_[0].y = p[0].y * 32.0f;
        _nj_2d_clip_[1].x = p[1].x * 32.0f + 31.0f;
        _nj_2d_clip_[1].y = p[1].y * 32.0f + 31.0f;
    } else {
        _nj_2d_clip_[0].x = 0.0f;
        _nj_2d_clip_[0].y = 0.0f;
        _nj_2d_clip_[1].x = _nj_screen_.w - 1.0f;
        _nj_2d_clip_[1].y = _nj_screen_.h - 1.0f;
    }
}

void njGetSystemAttr(void *buf)
{
    njMemCopy(buf, _nj_current_ctx_, 0xc0);
}

void njSetSystemAttr(void *buf)
{
    njMemCopy(_nj_current_ctx_, buf, 0xc0);
    kmSetVertexRenderState(_nj_current_ctx_);
}

void njStopDisplay(void)
{
    kmStopDisplayFrameBuffer();
}

void njColorClampMode(Sint32 mode)
{
    _nj_current_ctx_->RenderState = 0x40000;
    switch (mode) {
    case 1:
        _nj_current_ctx_->bColorClamp = 1;
        break;
    case 0:
        _nj_current_ctx_->bColorClamp = 0;
        break;
    }
    kmProcessVertexRenderState(_nj_current_ctx_);
    kmSetVertexRenderState(_nj_current_ctx_);
}

void njSetColorClamp(Uint32 lo, Uint32 hi)
{
    KMPACKEDARGB min;
    KMPACKEDARGB max;

    min.dwPacked = lo;
    max.dwPacked = hi;
    kmSetColorClampValue(min, max);
}

void njAdjustDisplay(Uint32 a)
{
    kmAdjustDisplayCenter(a);
}

void njSetBorderColor(Uint32 color)
{
    kmSetBorderColor(*(KMPACKEDARGB *)&color);
}

void njGetSystemInfo(NJS_SYSTEMINFO *info)
{
    KMSYSTEMMETRICS m;

    kmfGetInternalSystemMetrics(&m);
    info->cur = m.vsync0;
    info->last = m.vsync1;
    if (info->peak < info->last)
        info->peak = m.vsync1;
    njMemCopy(info->info0, m.metrics80, 20);
    njMemCopy(info->info1, m.metrics94, 20);
    info->time0 = (Float)m.count0 * 1.28f;
    info->time1 = (Float)m.count1 * 1.28f;
    _nj_frame_addr_0_ = m.addr0 | 0xa5000000;
    _nj_frame_addr_1_ = m.addr1 | 0xa5000000;
    info->op = _nj_vertex_buffer_->op - _nj_start_vertex_op;
    info->om = _nj_vertex_buffer_->om - _nj_start_vertex_om;
    info->tp = _nj_vertex_buffer_->tp - _nj_start_vertex_tp;
    info->tm = _nj_vertex_buffer_->tm - _nj_start_vertex_tm;
    info->pt = _nj_vertex_buffer_->pt - _nj_start_vertex_pt;
}

void njSetWaitVsyncCount(Uint32 count)
{
    _nj_waitvsync_count = count;
    kmSetWaitVsyncCount(count);
}
