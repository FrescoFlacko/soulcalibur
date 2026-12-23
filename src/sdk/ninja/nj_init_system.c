/* @unit 8c221624-8c2224e0 @shc 5.1r08 -noextra */
typedef int Sint32;
typedef unsigned int Uint32;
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
    Uint32 pad00[6];
    Uint32 busy;
    Uint32 enable;
} NJS_IMG;

typedef struct {
    Uint32 m00;
    Uint32 m04;
    Uint32 m08;
    Uint32 m0c;
    Uint32 m10;
    Uint32 m14;
    Uint32 m18;
    Uint32 m1c;
    Uint32 m20;
    Uint32 m24;
    Uint32 m28;
    Uint32 m2c;
    Uint32 m30;
    Uint32 m34;
    Uint32 m38;
    Uint32 m3c;
    Uint32 m40;
    Uint32 m44;
    Uint32 m48;
    Uint32 m4c;
    Uint32 m50;
    Uint32 m54;
    Uint32 m58;
    Uint32 m5c;
    Uint32 m60;
    Uint32 m64;
    Uint32 m68;
    Uint32 m6c;
    Float f70;
    Float f74;
    Float f78;
    Float f7c;
    Float f80;
    Float f84;
    Float f88;
    Float f8c;
    Uint32 pcw;
    Uint32 isp;
    Uint32 tsp;
    Uint32 pad9c[9];
} NJS_CONTEXT;

typedef struct {
    Uint32 op;
    Uint32 om;
    Uint32 tp;
    Uint32 tm;
    Uint32 pt;
} NJS_VERTEXBUFFER;

typedef struct {
    Uint32 size;
    Uint32 flags;
    void **ppSurface;
    Uint32 numFrameBuffer;
    Uint32 width;
    Uint32 height;
    Uint32 bpp;
    Uint32 texMemSize;
    NJS_VERTEXBUFFER **buffer;
    Sint32 vertexAddr;
    Uint32 vertexSize;
    Float ratio0;
    Float ratio1;
    Float ratio2;
    Float ratio3;
    Float ratio4;
    Uint32 pad40[7];
    Uint32 passInfo;
} NJS_SYSTEMCONFIG;

typedef struct {
    Uint32 pcw;
    Float x;
    Float y;
    Float z;
    Uint32 pad10[2];
    Uint32 color;
    Uint32 pad1c;
} NJS_BGVERTEX;

typedef struct {
    Float f[16];
    Uint32 count;
    Uint32 pad44[31];
} NJS_EASYLIGHT;

extern Uint32 _nj_texture_memory_size;
extern NJS_SYSTEMCONFIG _nj_SystemConfigStruct_;
extern Uint32 _nj_tex_max_free_size;
extern Uint32 g_nj_user_vertex_buffer_addr;
extern Uint32 g_nj_user_vertex_buffer_size;
extern volatile Sint32 _nj_eor_flag_;
extern volatile Sint32 _nj_render_flag_;
extern volatile Sint32 _nj_eov_flag_;
extern void (*_nj_eor_function_)(void);
extern void (*_nj_eor_function2_)(void);
extern volatile Sint32 _nj_fatal_err_callback_;
extern Uint32 _nj_blank_chain_id_;
extern volatile Uint32 _nj_blank_count_;
extern NJS_IMG *_nj_img;
extern Uint32 _nj_display_mode_;
extern Uint32 _nj_frame_mode_;
extern Uint32 _nj_waitvsync_count;
extern NJS_SCREEN _nj_screen_;
extern Sint32 _nj_system_width_;
extern Sint32 _nj_system_height_;
extern void *_nj_ppSurfaceArray[2];
extern Uint32 _nj_framebuffer_surface0_;
extern Uint32 _nj_framebuffer_surface1_;
extern Uint32 _nj_vertex_buffer_size_;
extern NJS_VERTEXBUFFER *_nj_vertex_buffer_;
extern Uint32 _nj_draw_polygon_;
extern Uint32 _nj_calc_polygon_;
extern Uint32 _nj_calc_vertex_;
extern Float _nj_near_clip_;
extern Float _nj_far_clip_;
extern Float _nj_scr_aspect_x_;
extern Float _nj_scr_aspect_y_;
extern NJS_POINT2 _nj_2d_clip_[2];
extern Uint32 _nj_control_3d_flag_;
extern Uint32 _nj_motion_callback_;
extern Uint32 _nj_vsync_count_;
extern NJS_CONTEXT _nj_context_[6];
extern Uint32 _nj_ctx_color_mode_[6];
extern NJS_CONTEXT _nj_background_ctx_;
extern NJS_CONTEXT *_nj_current_ctx_;
extern Uint32 *_nj_color_mode_;
extern const NJS_EASYLIGHT k_nj_default_easy_multilight;
extern const NJS_EASYLIGHT k_nj_default_easy_light;
extern NJS_EASYLIGHT _nj_cnk_easy_multilight_buffer_;
extern NJS_EASYLIGHT _nj_easylight_default_;
extern Uint32 nj_vsync_chain;
extern Uint32 _nj_vertex_2v_type_;
extern Sint32 _nj_vertex_buffer_op_;
extern Sint32 _nj_vertex_buffer_om_;
extern Sint32 _nj_vertex_buffer_tp_;
extern Sint32 _nj_vertex_buffer_tm_;
extern Sint32 _nj_vertex_buffer_pt_;
extern Uint32 _nj_wait_vsync_in_;
extern Uint32 _nj_wait_vsync_out_;
extern Uint32 _nj_start_vertex_op;
extern Uint32 _nj_start_vertex_om;
extern Uint32 _nj_start_vertex_tp;
extern Uint32 _nj_start_vertex_tm;
extern Uint32 _nj_start_vertex_pt;
extern Float _nj_screen_w_;
extern Float _nj_screen_h_;
extern Uint32 k_nj_version;
extern void (*_NJ_GO_TO_LOOP)(void);
extern Uint32 njCalcTexture();
extern Uint32 syTmrGetCount(void);
extern Uint32 syTmrDiffCount(Uint32, Uint32);
extern Uint32 syTmrMicroToCount();
extern Uint32 syMalloc();
extern Uint32 syChainAddHandler();
extern void kmProcessVertexRenderState();
extern void kmySetCullingValue(Float);
#include "machine.h"

void njInitGlobal(void);
void njChangeGlobal(void);
void njInitContext(NJS_CONTEXT *ctx);
void njSetCurrentContext(Uint32 n);

void njSetTextureMemorySize(Uint32 size)
{
    _nj_texture_memory_size = size;
}

void njChangeTextureMemorySize(Uint32 size)
{
    _nj_texture_memory_size = size;
    _nj_SystemConfigStruct_.texMemSize = _nj_texture_memory_size;
    kmSetSystemConfiguration(&_nj_SystemConfigStruct_);
    _nj_tex_max_free_size = njCalcTexture(0);
}

void njSetVertexBuffer(Uint32 addr, Uint32 size)
{
    addr |= 0xa0000000;
    g_nj_user_vertex_buffer_addr = addr;
    g_nj_user_vertex_buffer_size = size;
}

void njSetEORflag(void)
{
    void (*fn)(void);

    _nj_eor_flag_ = 0;
    _nj_render_flag_ = 1;
    fn = _nj_eor_function2_;
    if (fn)
        fn();
}

void njSetEOVflag(void)
{
    _nj_eov_flag_ = 0;
}

void njSetERRflag(Uint32 err)
{
    _nj_fatal_err_callback_ = err;
}

void njBlank(void)
{
    if (_nj_render_flag_)
        syChainDeleteHandler(_nj_blank_chain_id_);
    _nj_blank_count_++;
}

void waitVsync(void)
{
    volatile Uint32 *reg = (volatile Uint32 *)0xa05f810c;

    while (*reg & 0x1ff)
        ;
    while (!(*reg & 0x1ff))
        ;
}

void G2FifoIsEmpty(Sint32 *empty)
{
    *empty = (*(volatile Uint32 *)0xa05f688c & 0x20) ? 0 : 1;
}

void njSetVideoMode(Uint32 mode)
{
    volatile Uint32 *reg;
    Sint32 empty = 0;
    Sint32 run[4];
    Uint32 mask;
    Uint32 v;
    Sint32 i;

    mask = get_imask();
    set_imask(15);
    for (i = 0; i < 4; i++) {
        if (_nj_img[i].busy & 1) {
            _nj_img[i].enable = 0;
            run[i] = 1;
        } else {
            run[i] = 0;
        }
    }
    while (empty != 1)
        G2FifoIsEmpty(&empty);
    reg = (volatile Uint32 *)0xa0702c00;
    v = *reg;
    v = (v & ~0x300) | mode;
    *reg = v;
    for (i = 0; i < 4; i++) {
        if (run[i] == 1)
            _nj_img[i].enable = 1;
    }
    set_imask(mask);
}

void njSetVideoModeChange(Uint32 mode)
{
    Uint32 v;

    syG2Read(0xa0702c00, &v, 4, 1, 0, 0);
    v = (v & ~0x300) | mode;
    syG2Write(&v, 0xa0702c00, 4, 1, 0, 0);
}

void njInitSystem(Uint32 mode, Uint32 frame, Uint32 count)
{
    Uint32 res = mode & 3;
    volatile Uint32 *reg;
    Uint32 disp;
    Uint32 bpp;
    Uint32 aa;

    _nj_display_mode_ = mode;
    _nj_frame_mode_ = frame;
    _nj_waitvsync_count = count;
    disp = mode & 0xfff;
    if (mode & 0x10) {
        _nj_screen_.w = 640.0f;
        _nj_system_width_ = 640;
    } else {
        _nj_screen_.w = 320.0f;
        _nj_system_width_ = 320;
    }
    if (mode & 0x20) {
        _nj_screen_.h = 480.0f;
        _nj_system_height_ = 480;
    } else {
        _nj_screen_.h = 240.0f;
        _nj_system_height_ = 240;
    }
    if (res == 1) {
        waitVsync();
        njSetVideoMode(0);
        _nj_screen_.w = 640.0f;
        _nj_system_width_ = 640;
        _nj_screen_.h = 480.0f;
        _nj_system_height_ = 480;
    } else {
        Sint32 cable = syCblCheckCable();

        waitVsync();
        switch (cable) {
        case 2:
            njSetVideoMode(0x200);
            break;
        case 3:
            njSetVideoMode(0x300);
            break;
        case 1:
            njSetVideoMode(0x100);
            break;
        default:
            njSetVideoMode(0x300);
            break;
        }
    }
    if (mode & 0x10000) {
        _nj_screen_.w *= 2.0f;
        aa = 1;
        if (_nj_screen_.h == 240.0f)
            _nj_screen_.h = 480.0f;
    } else {
        aa = 0;
    }
    switch (frame) {
    case 0:
        bpp = 0;
        break;
    case 1:
        bpp = 1;
        break;
    case 3:
        bpp = 3;
        break;
    case 4:
        bpp = 4;
        break;
    case 5:
        bpp = 5;
        break;
    }
    reg = (volatile Uint32 *)0xa05f80e8;
    *reg = *reg | 8;
    reg = (volatile Uint32 *)0xa05f6900;
    *reg = 8;
    while (!(*reg & 8))
        ;
    kmInitDevice(res);
    kmi_set_display_mode(disp, bpp, 1, aa);
    _nj_SystemConfigStruct_.size = 0x60;
    _nj_SystemConfigStruct_.flags = 1;
    _nj_ppSurfaceArray[0] = &_nj_framebuffer_surface0_;
    _nj_ppSurfaceArray[1] = &_nj_framebuffer_surface1_;
    _nj_SystemConfigStruct_.ppSurface = _nj_ppSurfaceArray;
    _nj_SystemConfigStruct_.width = 0;
    _nj_SystemConfigStruct_.height = 0;
    _nj_SystemConfigStruct_.texMemSize = _nj_texture_memory_size;
    _nj_vertex_buffer_size_ = 0;
    _nj_SystemConfigStruct_.buffer = &_nj_vertex_buffer_;
    _nj_SystemConfigStruct_.vertexAddr = 0;
    _nj_SystemConfigStruct_.vertexSize = 0;
    _nj_SystemConfigStruct_.ratio0 = 0.0f;
    _nj_SystemConfigStruct_.ratio1 = 0.0f;
    _nj_SystemConfigStruct_.ratio2 = 0.0f;
    _nj_SystemConfigStruct_.ratio3 = 0.0f;
    _nj_SystemConfigStruct_.ratio4 = 0.0f;
    _nj_render_flag_ = 0;
    _nj_eor_flag_ = 0;
    _nj_eov_flag_ = 1;
    _nj_fatal_err_callback_ = 0;
    kmSetEORCallback(njSetEORflag, 0);
    kmSetEndOfVertexCallback(njSetEOVflag, 0);
    kmfSetFatalErrorCallback(njSetERRflag);
    kmSetWaitVsyncCount(_nj_waitvsync_count);
    njInitGlobal();
    if ((*(volatile Uint32 *)0xa05f689c & 0xff) < 10) {
        njSetBorderColor(0xffff6600);
        _NJ_GO_TO_LOOP();
    }
}

void njChangeSystem(Uint32 mode, Uint32 frame, Uint32 count)
{
    Uint32 res;
    Uint32 disp;
    Uint32 bpp;
    Uint32 aa;

    _nj_frame_mode_ = frame;
    _nj_waitvsync_count = count;
    res = mode & 3;
    disp = mode & 0xfff;
    if (mode & 0x10) {
        _nj_screen_.w = 640.0f;
        _nj_system_width_ = 640;
    } else {
        _nj_screen_.w = 320.0f;
        _nj_system_width_ = 320;
    }
    if (mode & 0x20) {
        _nj_screen_.h = 480.0f;
        _nj_system_height_ = 480;
    } else {
        _nj_screen_.h = 240.0f;
        _nj_system_height_ = 240;
    }
    if (res == 1) {
        waitVsync();
        njSetVideoMode(0);
        _nj_screen_.w = 640.0f;
        _nj_system_width_ = 640;
        _nj_screen_.h = 480.0f;
        _nj_system_height_ = 480;
    } else {
        Sint32 cable = syCblCheckCable();

        waitVsync();
        switch (cable) {
        case 2:
            njSetVideoModeChange(0x200);
            break;
        case 3:
            njSetVideoModeChange(0x300);
            break;
        case 1:
            njSetVideoModeChange(0x100);
            break;
        default:
            njSetVideoModeChange(0x300);
            break;
        }
    }
    if (mode & 0x10000) {
        _nj_screen_.w *= 2.0f;
        aa = 1;
        if (_nj_screen_.h == 240.0f)
            _nj_screen_.h = 480.0f;
    } else {
        aa = 0;
    }
    switch (frame) {
    case 0:
        bpp = 0;
        break;
    case 1:
        bpp = 1;
        break;
    case 3:
        bpp = 3;
        break;
    case 4:
        bpp = 4;
        break;
    case 5:
        bpp = 5;
        break;
    }
    _nj_SystemConfigStruct_.texMemSize = _nj_texture_memory_size;
    kmi_set_display_mode(disp, bpp, 1, aa);
    kmSetWaitVsyncCount(_nj_waitvsync_count);
    _nj_render_flag_ = 0;
    _nj_eor_flag_ = 0;
    _nj_eov_flag_ = 1;
    _nj_fatal_err_callback_ = 0;
    kmSetEORCallback(njSetEORflag, 0);
    kmSetEndOfVertexCallback(njSetEOVflag, 0);
    kmfSetFatalErrorCallback(njSetERRflag);
    njChangeGlobal();
}

void njInitGlobal(void)
{
    NJS_POINT2 clip[2];
    NJS_POINT2 *p;
    NJS_POINT2 *d;
    Uint32 i;

    _nj_calc_vertex_ = 0;
    _nj_calc_polygon_ = 0;
    _nj_draw_polygon_ = 0;
    _nj_screen_.cx = _nj_screen_.w / 2.0f;
    _nj_screen_.cy = _nj_screen_.h / 2.0f;
    _nj_scr_aspect_x_ = 1.0f;
    _nj_scr_aspect_y_ = 1.0f;
    _nj_screen_.dist = 500.0f;
    _nj_near_clip_ = 1.0f;
    _nj_far_clip_ = 60000.0f;
    _nj_control_3d_flag_ = 0;
    _nj_vsync_count_ = 0;
    _nj_motion_callback_ = 0;
    p = clip;
    p->x = 0.0f;
    p->y = 0.0f;
    clip[1].x = _nj_screen_.w - 1.0f;
    clip[1].y = _nj_screen_.h - 1.0f;
    d = _nj_2d_clip_;
    d->x = p->x;
    d->y = p->y;
    d = _nj_2d_clip_ + 1;
    d->x = clip[1].x;
    d->y = clip[1].y;
    njLightSystemInit();
    for (i = 0; i < 6; i++) {
        njInitContext(&_nj_context_[i]);
        _nj_ctx_color_mode_[i] = 0x80012;
    }
    njInitContext(&_nj_background_ctx_);
    _nj_background_ctx_.m00 = 0xc0;
    _nj_background_ctx_.m2c = 10;
    _nj_background_ctx_.m30 = 11;
    kmProcessVertexRenderState(&_nj_background_ctx_);
    kmSetBackGroundRenderState(&_nj_background_ctx_);
    njInitSprite();
    kmySetCullingValue(0.01f);
    njSetCurrentContext(0);
    {
        NJS_EASYLIGHT l;
        Float *s = (Float *)&l;
        Float *e;

        l = k_nj_default_easy_multilight;
        e = (Float *)&_nj_cnk_easy_multilight_buffer_;
        for (i = 0; i < 48; i++)
            e[i] = s[i];
        *(Uint32 *)(e + 16) = 3;
    }
    {
        NJS_EASYLIGHT l;
        Float *s = (Float *)&l;
        Float *e;

        l = k_nj_default_easy_light;
        e = (Float *)&_nj_easylight_default_;
        for (i = 0; i < 48; i++)
            e[i] = s[i];
        *(Uint32 *)(e + 16) = 3;
    }
    nj_vsync_chain = 0;
}

void njChangeGlobal(void)
{
    NJS_POINT2 clip[2];
    NJS_POINT2 *p;
    NJS_POINT2 *d;

    _nj_calc_vertex_ = 0;
    _nj_calc_polygon_ = 0;
    _nj_draw_polygon_ = 0;
    _nj_screen_.cx = _nj_screen_.w / 2.0f;
    _nj_screen_.cy = _nj_screen_.h / 2.0f;
    p = clip;
    p->x = 0.0f;
    p->y = 0.0f;
    clip[1].x = _nj_screen_.w - 1.0f;
    clip[1].y = _nj_screen_.h - 1.0f;
    d = _nj_2d_clip_;
    d->x = p->x;
    d->y = p->y;
    d++;
    d->x = clip[1].x;
    d->y = clip[1].y;
}

void njInitVertexBuffer(Sint32 op, Sint32 om, Sint32 tp, Sint32 tm, Sint32 pt)
{
    Float total;
    Float rop, rom, rtp, rtm, rpt;

    _nj_vertex_2v_type_ = 0;
    if (op < 0) {
        _nj_SystemConfigStruct_.flags = 0x100010;
        _nj_SystemConfigStruct_.passInfo = 0x20;
        op = 100;
        _nj_vertex_2v_type_ = 1;
    } else if (tp < 0) {
        _nj_SystemConfigStruct_.flags = 0x100010;
        _nj_SystemConfigStruct_.passInfo = 0x22;
        tp = 100;
        _nj_vertex_2v_type_ = 2;
    } else if (pt < 0) {
        _nj_SystemConfigStruct_.flags = 0x100010;
        _nj_SystemConfigStruct_.passInfo = 0x24;
        pt = 100;
        _nj_vertex_2v_type_ = 2;
    } else {
        _nj_SystemConfigStruct_.flags = 0x100000;
        _nj_SystemConfigStruct_.passInfo = 0;
    }
    _nj_vertex_buffer_op_ = op;
    _nj_vertex_buffer_om_ = om;
    _nj_vertex_buffer_tp_ = tp;
    _nj_vertex_buffer_tm_ = tm;
    _nj_vertex_buffer_pt_ = pt;
    _nj_vertex_buffer_size_ = op + om + tp + tm + pt;
    if (g_nj_user_vertex_buffer_addr == 0) {
        Uint32 old = _nj_SystemConfigStruct_.vertexAddr;

        if (old)
            syMalloc_default_free(old & 0x8fffffff);
        total = _nj_vertex_buffer_size_;
        _nj_SystemConfigStruct_.vertexAddr =
            syMalloc(_nj_vertex_buffer_size_ * 4 + 0x160) | 0x20000000;
        _nj_SystemConfigStruct_.vertexSize = _nj_vertex_buffer_size_ + 0x58;
    } else if (g_nj_user_vertex_buffer_size >= _nj_vertex_buffer_size_ * 4 + 0x160) {
        total = _nj_vertex_buffer_size_;
        _nj_SystemConfigStruct_.vertexAddr = g_nj_user_vertex_buffer_addr;
        _nj_SystemConfigStruct_.vertexSize = _nj_vertex_buffer_size_ + 0x58;
    } else {
        total = _nj_vertex_buffer_size_;
        _nj_SystemConfigStruct_.vertexAddr = 0;
        _nj_SystemConfigStruct_.vertexSize = 0;
    }
    rop = op * 100.0f / total;
    rom = om * 100.0f / total;
    rtp = tp * 100.0f / total;
    rtm = tm * 100.0f / total;
    rpt = pt * 100.0f / total;
    _nj_SystemConfigStruct_.ratio0 = rop;
    _nj_SystemConfigStruct_.ratio1 = rom;
    _nj_SystemConfigStruct_.ratio2 = rtp;
    _nj_SystemConfigStruct_.ratio3 = rtm;
    _nj_SystemConfigStruct_.ratio4 = rpt;
    waitVsync();
    kmSetSystemConfiguration(&_nj_SystemConfigStruct_);
    _nj_tex_max_free_size = njCalcTexture(0);
}

void njSetCurrentContext(Uint32 n)
{
    _nj_current_ctx_ = &_nj_context_[n];
    kmSetVertexRenderState(_nj_current_ctx_);
    _nj_color_mode_ = &_nj_ctx_color_mode_[n];
}

void njInitContext(NJS_CONTEXT *ctx)
{
    ctx->m00 = 0x3f3ffff;
    ctx->m04 = 0;
    ctx->m08 = 0;
    ctx->m0c = 1;
    ctx->m10 = 0;
    ctx->m14 = 6;
    ctx->m18 = 1;
    ctx->m1c = 0;
    ctx->m20 = 1;
    ctx->m24 = 0;
    ctx->m28 = 0;
    ctx->m2c = 8;
    ctx->m30 = 6;
    ctx->m34 = 0;
    ctx->m38 = 0;
    ctx->m3c = 2;
    ctx->m40 = 0;
    ctx->m44 = 0;
    ctx->m48 = 0;
    ctx->m50 = 0;
    ctx->m4c = 0;
    ctx->m54 = 0;
    ctx->m58 = 0;
    ctx->m5c = 4;
    ctx->m60 = 3;
    ctx->m6c = 0;
    ctx->m64 = 0;
    ctx->m68 = 0;
    ctx->f70 = 1.0f;
    ctx->f74 = 1.0f;
    ctx->f78 = 1.0f;
    ctx->f7c = 1.0f;
    ctx->f80 = 1.0f;
    ctx->f84 = 0.0f;
    ctx->f88 = 0.0f;
    ctx->f8c = 0.0f;
    kmProcessVertexRenderState(ctx);
}

void njSetEORFunction(void (*fn)(void))
{
    _nj_eor_function_ = fn;
}

void njSetEORCallBackFunction(void (*fn)(void))
{
    _nj_eor_function2_ = fn;
}

void njExeEORFunction(void)
{
    void (*fn)(void) = _nj_eor_function_;

    if (fn)
        fn();
}

void njWaitVSync(void)
{
    NJS_VERTEXBUFFER *p;
    Uint32 t = 0;

    _nj_wait_vsync_in_ = syTmrGetCount();
    if (_nj_render_flag_) {
        while (_nj_eor_flag_ && t < 0x28870) {
            t = syTmrGetCount();
            t = syTmrDiffCount(_nj_wait_vsync_in_, t);
            t = syTmrMicroToCount(t);
        }
        if (t < 0x28870)
            njExeEORFunction();
    }
    _nj_eor_flag_ = 1;
    kmRender();
    _nj_calc_vertex_ = 0;
    _nj_calc_polygon_ = 0;
    _nj_draw_polygon_ = 0;
    _nj_vsync_count_++;
    kmFlipFrameBuffer();
    pdExecPeripheralServer();
    _nj_wait_vsync_out_ = syTmrGetCount();
    p = _nj_vertex_buffer_;
    _nj_start_vertex_op = p->op;
    _nj_start_vertex_om = p->om;
    _nj_start_vertex_tp = p->tp;
    _nj_start_vertex_tm = p->tm;
    _nj_start_vertex_pt = p->pt;
}

void njRenderStart(void)
{
    _nj_eor_flag_ = 1;
    kmRender();
    _nj_calc_vertex_ = 0;
    _nj_calc_polygon_ = 0;
    _nj_draw_polygon_ = 0;
}

void njFlipFrameBuffer(void)
{
    _nj_wait_vsync_in_ = syTmrGetCount();
    kmFlipFrameBuffer();
    _nj_vsync_count_++;
    _nj_wait_vsync_out_ = syTmrGetCount();
}

void njSetVSyncFunction(Uint32 fn)
{
    if (nj_vsync_chain) {
        syChainDeleteHandler(nj_vsync_chain);
        nj_vsync_chain = 0;
    }
    if (fn)
        nj_vsync_chain = syChainAddHandler(0x900, fn, 0x58, 0);
}

void njSetBackColor(Uint32 c0, Uint32 c1, Uint32 c2)
{
    NJS_BGVERTEX v[3];
    NJS_BGVERTEX *p[3];

    v[0].pcw = 0xe0000000;
    v[0].x = 0.0f;
    v[0].y = 0.0f;
    v[0].z = 0.00001f;
    v[0].color = c0;
    v[1].pcw = 0xe0000000;
    v[1].x = _nj_screen_w_;
    v[1].y = 0.0f;
    v[1].z = 0.00001f;
    v[1].color = c1;
    v[2].pcw = 0xf0000000;
    v[2].x = 0.0f;
    v[2].y = _nj_screen_h_;
    v[2].z = 0.00001f;
    v[2].color = c2;
    p[0] = &v[0];
    p[1] = &v[1];
    p[2] = &v[2];
    kmSetBackGroundPlane(p, 0, 32);
}

Uint32 njVersion(void)
{
    return k_nj_version;
}

void njExitSystem(void)
{
    kmDiscardVertexBuffer(&_nj_vertex_buffer_);
    if (g_nj_user_vertex_buffer_addr == 0)
        syMalloc_default_free(_nj_SystemConfigStruct_.vertexAddr & 0x8fffffff);
}

void njSetColorMode(Uint32 mode)
{
    if (*_nj_color_mode_ != mode) {
        Uint32 pcw, isp, tsp;

        pcw = _nj_current_ctx_->pcw;
        pcw &= 0xfdffff00;
        isp = _nj_current_ctx_->isp;
        tsp = _nj_current_ctx_->tsp;
        tsp &= 0xffe7ffff;
        pcw |= mode & 0x20000ff;
        tsp |= mode & 0x180000;
        _nj_current_ctx_->pcw = pcw;
        _nj_current_ctx_->isp = isp;
        _nj_current_ctx_->tsp = tsp;
        kmSetVertexRenderState(_nj_current_ctx_);
        *_nj_color_mode_ = mode;
    }
}

Uint32 njGetColorMode(void)
{
    return *_nj_color_mode_;
}
