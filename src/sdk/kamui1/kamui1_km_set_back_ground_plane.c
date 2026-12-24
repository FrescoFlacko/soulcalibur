/* @unit 8c223f40-8c224280 @fill 00:0900:0900 @poolalign 32 @shc 5.1r08 */
/* Kamui: background plane dispatch, sort mode, clipping, display position and scaling. */
typedef unsigned int U32;
typedef int (*BackgroundWriter)(void *vertex);
/* the part of Kamui's device record this file uses */
typedef struct {
    U32 version_to_video_mode[9];
    U32 display_mode; /* 24 */
    int format;
    U32 dither_to_strip_buffer[3];
    int adjust; /* 38 */
    int adjust_lines;
    U32 fb_width;
    U32 height; /* 44 */
    U32 display_width_to_offset_x[3];
    int margin; /* 54 */
    U32 origin_x_to_alpha_threshold[19];
    U32 packet[62]; /* a4 */
    U32 background_size_to_background_offset_color[9];
    U32 changed; /* 1c0 */
    int auto_sort;
    U32 palette_on;
    int palette_a;
    int palette_b;
    U32 another_modifier_to_ta_busy[17];
    U32 base[2]; /* 218 */
    U32 render_timeout_to_callback_pending[35];
    U32 clip_x; /* 2ac */
    U32 clip_y;
    U32 fb_burst_control;
    U32 scaling; /* 2b8 */
    int pitch;
    U32 video; /* 2c0 */
} KmDevice;
extern volatile KmDevice kmiDeviceExtension;
extern BackgroundWriter kmiBackGroundPlaneFuncs[];
#define DEVICE kmiDeviceExtension
extern int kmiWriteRegister(U32 reg, U32 value);
extern void kmiDiscardRenderPipeline(void);
extern void kmiResetBoard(void);
#define KM_VGA 1
#define KMI_IS_VGA ((DEVICE.display_mode & KM_VGA) == KM_VGA ? 1U : 0U)
#define KM_BAD_PARAMETER 0xdddd

void kmSetBackGroundPlane(void *vertex, U32 type, int size)
{
    kmiBackGroundPlaneFuncs[type](vertex);
    DEVICE.packet[0] &= 0xfff00000;
}

int kmSetAutoSortMode(int bEnable)
{
    int ret;
    if (0U) {
        return 0;
    } /* SHC regalloc barrier */
    if (DEVICE.auto_sort == bEnable) {
        DEVICE.changed = 3;
        if (bEnable == 1) {
            DEVICE.auto_sort = 0;
        } else {
            DEVICE.auto_sort = 1;
        }
    }
    return ret;
}

int kmSetGlobalClipping(int a, int b)
{
    DEVICE.palette_on = 1;
    DEVICE.palette_a = a;
    DEVICE.palette_b = b;
    DEVICE.changed = 3;
    return 0;
}

int kmSetPixelClipping(int x1, int y1, int x2, int y2)
{
    U32 value;

    if (x1 > x2 || y1 > y2) {
        return KM_BAD_PARAMETER;
    }
    if (x2 > 2047) {
        x2 = 2047;
    }
    if (y2 > 2047) {
        y2 = 2047;
    }
    if (DEVICE.format == 4) {
        x1 = (x1 + 1) & ~1;
        y1 = (y1 + 1) & ~1;
        x2 &= ~1;
        y2 &= ~1;
    }
    value = (x1 & 2047) | ((x2 & 2047) << 16);
    DEVICE.clip_x = value;
    value = (y1 & 2047) | ((y2 & 2047) << 16);
    DEVICE.clip_y = value;
    return 0;
}

int kmSetUserClipLevelAdjust(int mode, int *out)
{
    unsigned int val;
    unsigned int h;

    if (DEVICE.adjust == 1) {
        int d = (DEVICE.adjust_lines * DEVICE.pitch) << 3;
        DEVICE.base[0] = DEVICE.base[0] - d;
        DEVICE.base[1] = DEVICE.base[1] - d;
    }
    switch (mode) {
    case 0:
        DEVICE.adjust_lines = 0;
        break;
    case 1:
        if (KMI_IS_VGA == 1 || (DEVICE.display_mode & 32)) {
            DEVICE.adjust_lines = 16;
        } else {
            DEVICE.adjust_lines = 8;
        }
        {
            int d = (DEVICE.adjust_lines * DEVICE.pitch) << 3;
            DEVICE.base[0] = DEVICE.base[0] + d;
            DEVICE.base[1] = DEVICE.base[1] + d;
        }
        break;
    }
    val = DEVICE.scaling & 0xfff003ff;
    h = DEVICE.height;
    if (DEVICE.adjust_lines < DEVICE.margin) {
        h = h - DEVICE.margin;
    } else {
        h = h - DEVICE.adjust_lines;
    }
    if (h + (U32)DEVICE.margin > DEVICE.height) {
        h = DEVICE.height - DEVICE.adjust_lines;
    }
    if (DEVICE.height < h) {
        DEVICE.height = h;
    }
    DEVICE.scaling = ((h & 1023) << 10) | val;
    kmiWriteRegister(0x44, 0);
    kmiWriteRegister(0x5c, DEVICE.scaling);
    kmiWriteRegister(0x44, DEVICE.video);
    DEVICE.adjust = mode;
    if (out != 0) {
        *out = DEVICE.adjust_lines;
    }
    return 0;
}

int kmSetForwardClipping(void)
{
    return 120;
}

int kmResetRenderer(void)
{
    kmiDiscardRenderPipeline();
    kmiResetBoard();
    return 0;
}
