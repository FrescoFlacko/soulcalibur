/* @unit 8c222ee0-8c2234e0 @fill 00:00:0900 @poolalign 32 @shc 5.1r08 -speed */
/* Kamui interrupt callbacks and their defaults (kmcalbac.c).
   The structure follows the Sonic Adventure decompilation, checked against this ROM. */
extern int _builtin_get_imask(void);
extern void _builtin_set_imask(int);
typedef unsigned int KMSTATUS;
typedef unsigned char KMBYTE;
typedef int KMINT32;
typedef int KMBOOLEAN;
typedef unsigned long KMDWORD;
typedef KMDWORD *PKMDWORD;
typedef float KMFLOAT;
typedef union _tagKMPACKEDARGB {
    KMDWORD dwPacked;
    struct {
        KMBYTE bBlue;
        KMBYTE bGreen;
        KMBYTE bRed;
        KMBYTE bAlpha;
    } byte;
} KMPACKEDARGB;
typedef void (*PKMCALLBACKFUNC)(void *pArgs);
typedef enum { KM_NTSC = 0, KM_VGA = 1, KM_PAL = 2 } KMVIDEOMODE;
#define KM_DSPMODE_INTERLACE 0x04
#define KM_DSPMODE_PSEUDONONINTERLACE 0x08
#define KM_DSPMODE_HEIGHT_480 0x020
struct kmi_ta_layout {
    KMDWORD region_array;
    KMDWORD object_list;
    KMDWORD isp_params;
    KMDWORD tsp_params;
};
struct kmi_version_info {
    KMDWORD major, minor, revision, build;

    char *copyright;
};
struct kmi_callback {
    PKMCALLBACKFUNC function;
    void *argument;
};
struct kmi_ta_bank {

    KMDWORD start;
    KMDWORD region_base;
    KMDWORD reserved_08;
    KMDWORD ol_base;
    KMDWORD ol_limit;
    KMDWORD next_opb_init;
    KMDWORD isp_base;
    KMDWORD isp_limit;
};
enum {
    END_RENDER_CALLBACK,
    VSYNC_CALLBACK,
    HSYNC_CALLBACK,
    TEXTURE_OVERFLOW_CALLBACK,
    STRIP_OVERRUN_CALLBACK,
    END_VERTEX_CALLBACK,
    END_YUV_CALLBACK,
    WAIT_VSYNC_CALLBACK,
    FATAL_ERROR_CALLBACK,
    CALLBACKS
};
#define KMI_CAP_SYNC_STATUS 0x02
struct kmi_device_extension {
    struct kmi_version_info *version;
    KMDWORD core;

    KMDWORD capabilities;
    unsigned char reserved_00c[8];
    KMDWORD memory_alignment;
    KMDWORD texture_memory_size;
    KMDWORD texture_memory_size2;
    KMINT32 video_mode;
    KMINT32 display_mode;
    KMINT32 bpp;
    KMBOOLEAN dither;
    KMBOOLEAN anti_alias;

    KMBOOLEAN strip_buffer;
    KMINT32 level_adjust;
    KMINT32 skip_lines;
    KMDWORD fb_width;
    KMDWORD fb_lines;
    KMDWORD display_width;
    KMDWORD display_height;

    KMINT32 offset_x;
    KMINT32 offset_y;
    KMINT32 origin_x;
    KMINT32 origin_y1;
    KMINT32 origin_y2;
    KMDWORD polling_ta;

    KMDWORD ta_options;
    struct kmi_ta_layout ta_layout[2];
    KMDWORD bank_limit[2];
    KMDWORD isp_size;
    KMDWORD tsp_size;
    KMINT32 palette_mode;
    KMINT32 alpha_threshold;

    KMDWORD background_packet[62];
    KMDWORD background_size;
    KMDWORD background_isp;
    KMDWORD background_tsp;
    KMDWORD background_texture;
    KMDWORD background_skip;
    KMDWORD background_depth;

    KMDWORD background_tag;
    KMDWORD background_base_color;
    KMDWORD background_offset_color;

    KMINT32 regions_stale;

    KMBOOLEAN presort;
    KMBOOLEAN global_clip;
    KMDWORD global_clip_width;
    KMDWORD global_clip_height;

    KMBOOLEAN another_modifier;
    KMINT32 another_modifier_list;

    KMDWORD strip_length;

    KMINT32 vsync_remaining;

    KMINT32 vsync_wait;

    KMBOOLEAN wait_vsync;
    KMDWORD reserved_1ec;
    unsigned char reserved_1f0[0x18];

    KMDWORD render_busy;
    KMDWORD ta_busy;
    unsigned char reserved_210[8];

    KMINT32 field_offset[2];
    unsigned char reserved_220[4];
    KMDWORD render_timeout;
    KMDWORD vertex_timeout;
    KMDWORD vsync_timeout;

    struct kmi_callback callback[CALLBACKS];
    unsigned char reserved_278[4];

    KMDWORD stack_pointer;
    unsigned char reserved_280[0x20];
    KMBOOLEAN display_changed;
    KMDWORD reserved_2a4;

    KMDWORD callback_pending;

    KMDWORD fb_clip_x;
    KMDWORD fb_clip_y;
    KMDWORD fb_burst_control;
    KMDWORD fb_read_size;
    KMDWORD fb_write_stride;
    KMDWORD fb_read_control;
    KMDWORD fb_write_control;
    KMDWORD fb_read_start1;
    KMDWORD fb_read_start2;
    unsigned char reserved_2d0[8];
    KMDWORD sync_control;
    KMDWORD hblank_interrupt;
    KMDWORD vblank_interrupt;
    KMDWORD hblank;
    KMDWORD sync_load;
    KMDWORD vblank;
    KMDWORD sync_width;
    KMDWORD y_coefficients;
    KMDWORD scaler_control;
    KMDWORD video_control;
    KMDWORD video_start_x;
    KMDWORD video_start_y;
    unsigned char reserved_308[4];
    KMDWORD feed_config;

    KMDWORD picture_end;
    KMDWORD picture_start;
    KMDWORD picture_lines;
    unsigned char reserved_31c[0x10];

    KMDWORD fb_start[2];
    KMDWORD reserved_334[2];
    KMDWORD latency_model;
    unsigned char reserved_340[4];

    KMINT32 slot_state[4];

    KMINT32 write_slot;

    KMINT32 render_slot;

    KMINT32 ta_slot;

    KMDWORD lists_sent;

    KMDWORD lists_done;
    KMDWORD vsync_count;

    KMINT32 flip_pending;

    KMDWORD texture_render;

    KMDWORD slots_held;

    union {
        PKMDWORD row[5][4];
        PKMDWORD word[20];
    } list_start;

    KMDWORD list_size[5][4];
    KMDWORD vertex_buffer_model;
    KMDWORD vertex_buffer_list;
    KMDWORD flush_dma;

    KMINT32 frame_dma;
    KMINT32 frame_dma_wait;

    KMBOOLEAN common_modifier;
    PKMDWORD common_modifier_data;
    KMDWORD common_modifier_size;
    KMDWORD vertex_base;
    KMDWORD vertex_size;
    KMDWORD video_memory_size;

    KMDWORD isp_bytes;
    KMDWORD reserved_448;
    KMDWORD reserved_44c;

    KMDWORD ta_buffer_size;

    KMDWORD tiles_x;
    KMDWORD tiles_y;

    KMDWORD dummy_translucent;
    KMDWORD lists_used;
    struct kmi_ta_bank ta_bank[2];

    KMDWORD opb_downward;

    KMDWORD opaque_opb;
    KMDWORD opaque_modifier_opb;
    KMDWORD translucent_opb;
    KMDWORD translucent_modifier_opb;
    KMDWORD punchthrough_opb;
    KMDWORD list_limit[5];
};
#define VGA_MODE ((kmiDeviceExtension.display_mode & KM_VGA) == KM_VGA ? 1 : 0)
#define TWO_FIELDS                                                              ((kmiDeviceExtension.display_mode & KM_VGA) == KM_VGA ? 0                   : (kmiDeviceExtension.display_mode &                                       (KM_DSPMODE_INTERLACE | KM_DSPMODE_PSEUDONONINTERLACE |                 KM_DSPMODE_HEIGHT_480))                                                ? 1                                                                    : 0)
#define IMASK_ALL 15
#define HBLANK_INTERRUPT 0x0c8
#define SYNC_STATUS 0x10c
#define SCAN_LINE 0x3ff
#define HBLANK_LINE 0x3ff
#define HBLANK_START 0x03ff0000
extern volatile struct kmi_device_extension kmiDeviceExtension;
extern volatile struct kmi_device_extension *volatile kmiHardwareResource;
KMSTATUS kmSetEORCallback(PKMCALLBACKFUNC callback, void *argument);
KMSTATUS kmSetVSyncCallback(PKMCALLBACKFUNC callback, void *argument);
KMSTATUS kmSetHSyncCallback(PKMCALLBACKFUNC callback, void *argument);
KMSTATUS kmSetTexOverflowCallback(PKMCALLBACKFUNC callback, void *argument);
KMSTATUS kmSetStripOverRunCallback(PKMCALLBACKFUNC callback, void *argument);
KMSTATUS kmSetEndOfVertexCallback(PKMCALLBACKFUNC callback, void *argument);
KMSTATUS kmSetEndOfYUVCallback(PKMCALLBACKFUNC callback, void *argument);
KMSTATUS kmSetWaitVsyncCallback(PKMCALLBACKFUNC callback, void *argument);
KMSTATUS kmfSetFatalErrorCallback(PKMCALLBACKFUNC callback);
KMSTATUS kmSetHSyncLine(KMINT32 line);
KMSTATUS kmGetCurrentScanline(KMINT32 *line);
extern KMSTATUS kmSetBorderColor(KMPACKEDARGB color);
void kmiInitCallback(void);
void kmiRegisterCallback(volatile struct kmi_device_extension *device, KMINT32 slot, PKMCALLBACKFUNC callback, void *argument);
extern KMINT32 kmiEnableVSyncInterrupt(KMBOOLEAN enable);
extern KMINT32 kmiEnableHSyncInterrupt(KMBOOLEAN enable);
extern KMINT32 kmiWriteRegister(KMDWORD reg, KMDWORD value);
extern KMDWORD kmiReadRegister(KMDWORD reg);
void kmiNullCallback0(void *argument);
void kmiNullCallback1(void *argument);
void kmiNullCallback2(void *argument);
void kmiNullCallback3(void *argument);
void kmiNullCallback4(void *argument);
void kmiNullCallback5(void *argument);
void kmiNullCallback6(void *argument);
void kmiNullCallback7(void *argument);
void kmiDefaultFatalErrorCallback(void *error);
void kmi_set_default_callback(volatile struct kmi_device_extension *device, int slot);

void kmiInitCallback(void)
{
    kmiDeviceExtension.reserved_2a4 = 0;
    kmiDeviceExtension.callback[END_RENDER_CALLBACK].function =
        kmiNullCallback0;
    kmiDeviceExtension.callback[END_RENDER_CALLBACK].argument = 0;
    kmiDeviceExtension.callback[VSYNC_CALLBACK].function = kmiNullCallback1;
    kmiDeviceExtension.callback[VSYNC_CALLBACK].argument = 0;
    kmiDeviceExtension.callback[HSYNC_CALLBACK].function = kmiNullCallback2;
    kmiDeviceExtension.callback[HSYNC_CALLBACK].argument = 0;
    kmiDeviceExtension.callback[TEXTURE_OVERFLOW_CALLBACK].function =
        kmiNullCallback3;
    kmiDeviceExtension.callback[TEXTURE_OVERFLOW_CALLBACK].argument = 0;
    kmiDeviceExtension.callback[STRIP_OVERRUN_CALLBACK].function =
        kmiNullCallback4;
    kmiDeviceExtension.callback[STRIP_OVERRUN_CALLBACK].argument = 0;
    kmiDeviceExtension.callback[END_VERTEX_CALLBACK].function =
        kmiNullCallback5;
    kmiDeviceExtension.callback[END_VERTEX_CALLBACK].argument = 0;
    kmiDeviceExtension.callback[END_YUV_CALLBACK].function = kmiNullCallback6;
    kmiDeviceExtension.callback[END_YUV_CALLBACK].argument = 0;
    kmiDeviceExtension.callback[WAIT_VSYNC_CALLBACK].function =
        kmiNullCallback7;
    kmiDeviceExtension.callback[WAIT_VSYNC_CALLBACK].argument = 0;
    kmiDeviceExtension.callback[FATAL_ERROR_CALLBACK].function =
        kmiDefaultFatalErrorCallback;
    kmiDeviceExtension.callback[FATAL_ERROR_CALLBACK].argument = 0;
}

void kmi_set_default_callback(volatile struct kmi_device_extension *device,
                           int slot)
{
    switch (slot) {
    case END_RENDER_CALLBACK:
        device->callback[END_RENDER_CALLBACK].function = kmiNullCallback0;
        break;
    case VSYNC_CALLBACK:
        device->callback[VSYNC_CALLBACK].function = kmiNullCallback1;
        break;
    case HSYNC_CALLBACK:
        device->callback[HSYNC_CALLBACK].function = kmiNullCallback2;
        break;
    case TEXTURE_OVERFLOW_CALLBACK:
        device->callback[TEXTURE_OVERFLOW_CALLBACK].function =
            kmiNullCallback3;
        break;
    case STRIP_OVERRUN_CALLBACK:
        device->callback[STRIP_OVERRUN_CALLBACK].function =
            kmiNullCallback4;
        break;
    case END_VERTEX_CALLBACK:
        device->callback[END_VERTEX_CALLBACK].function = kmiNullCallback5;
        break;
    case END_YUV_CALLBACK:
        device->callback[END_YUV_CALLBACK].function = kmiNullCallback6;
        break;
    case WAIT_VSYNC_CALLBACK:
        device->callback[WAIT_VSYNC_CALLBACK].function = kmiNullCallback7;
        break;
    case FATAL_ERROR_CALLBACK:
        device->callback[FATAL_ERROR_CALLBACK].function = kmiDefaultFatalErrorCallback;
        break;
    }
}

void kmiRegisterCallback(volatile struct kmi_device_extension *device,
                         KMINT32 slot, PKMCALLBACKFUNC callback, void *argument)
{
    int mask = _builtin_get_imask();
    _builtin_set_imask(IMASK_ALL);
    if (callback) {

        ((struct kmi_device_extension *)device)->callback[slot].function =
            callback;
        device->callback[slot].argument = argument;
    } else {
        kmi_set_default_callback(device, slot);
    }
    _builtin_set_imask(mask);
}

KMSTATUS kmSetEORCallback(PKMCALLBACKFUNC callback, void *argument)
{
    kmiRegisterCallback(kmiHardwareResource, END_RENDER_CALLBACK, callback,
                        argument);
    return 0;
}

KMSTATUS kmSetVSyncCallback(PKMCALLBACKFUNC callback, void *argument)
{
    kmiEnableVSyncInterrupt(1);
    kmiRegisterCallback(kmiHardwareResource, VSYNC_CALLBACK, callback,
                        argument);
    return 0;
}

KMSTATUS kmSetHSyncCallback(PKMCALLBACKFUNC callback, void *argument)
{
    kmiEnableHSyncInterrupt(callback != 0);
    kmiRegisterCallback(kmiHardwareResource, HSYNC_CALLBACK, callback,
                        argument);
    return 0;
}

KMSTATUS kmSetHSyncLine(KMINT32 line)
{
    KMINT32 origin;
    KMINT32 lines;
    KMINT32 position;
    KMINT32 low;
    KMINT32 value;

    origin = kmiDeviceExtension.origin_y1 + kmiDeviceExtension.offset_y;
    if (TWO_FIELDS) {
        lines = kmiDeviceExtension.sync_load >> 17;
    } else {
        lines = kmiDeviceExtension.sync_load >> 16;
    }
    if (VGA_MODE) {
        position = line + origin;
    } else if (kmiDeviceExtension.display_mode & KM_DSPMODE_HEIGHT_480) {
        position = (line / 2) + origin;
    } else {
        position = line + origin;
    }
    if (position < 0) {
        position += lines;
    }
    if (position > lines) {
        position = lines;
    }
    if (position < 0) {
        position = 0;
    }

    low = position & HBLANK_LINE;
    value = kmiDeviceExtension.hblank_interrupt & HBLANK_START;
    value |= low;
    kmiDeviceExtension.hblank_interrupt = value;
    kmiWriteRegister(HBLANK_INTERRUPT, value);
    return 0;
}

KMSTATUS kmGetCurrentScanline(KMINT32 *line)
{

    register KMDWORD status;
    KMINT32 position;
    KMINT32 origin;
    KMINT32 visible;
    KMINT32 lines;
    KMFLOAT scale;

    if (kmiDeviceExtension.capabilities & KMI_CAP_SYNC_STATUS) {
        status = kmiReadRegister(SYNC_STATUS);
        position = status & SCAN_LINE;
    } else {
        position = 0;
    }
    scale = 1.0F;
    origin = kmiDeviceExtension.origin_y1 + kmiDeviceExtension.offset_y;
    if (VGA_MODE) {
        visible = 480;
    } else if (TWO_FIELDS) {
        if (kmiDeviceExtension.display_mode & KM_DSPMODE_HEIGHT_480) {
            visible = 480;

            scale = 1.0F;
            origin += origin;
        } else {
            visible = 240;
            origin += origin;
            scale = 0.5F;
        }
    } else {
        visible = 240;
    }
    lines = kmiDeviceExtension.sync_load >> 16;
    if (TWO_FIELDS) {

        if (status & 0x40000) {
            position++;
        }
    }

    position -= origin;
    position *= scale;
    if (position <= visible) {
        *line = position;
    } else {
        *line = position - lines;
    }
    return 0;
}

KMSTATUS kmSetTexOverflowCallback(PKMCALLBACKFUNC callback, void *argument)
{
    kmiRegisterCallback(kmiHardwareResource, TEXTURE_OVERFLOW_CALLBACK,
                        callback, argument);
    return 0;
}

KMSTATUS kmSetStripOverRunCallback(PKMCALLBACKFUNC callback, void *argument)
{
    kmiRegisterCallback(kmiHardwareResource, STRIP_OVERRUN_CALLBACK, callback,
                        argument);
    return 0;
}

KMSTATUS kmSetEndOfVertexCallback(PKMCALLBACKFUNC callback, void *argument)
{
    kmiRegisterCallback(kmiHardwareResource, END_VERTEX_CALLBACK, callback,
                        argument);
    return 0;
}

KMSTATUS kmSetEndOfYUVCallback(PKMCALLBACKFUNC callback, void *argument)
{
    kmiRegisterCallback(kmiHardwareResource, END_YUV_CALLBACK, callback,
                        argument);
    return 0;
}

KMSTATUS kmSetWaitVsyncCallback(PKMCALLBACKFUNC callback, void *argument)
{
    kmiRegisterCallback(kmiHardwareResource, WAIT_VSYNC_CALLBACK, callback,
                        argument);
    return 0;
}

KMSTATUS kmfSetFatalErrorCallback(PKMCALLBACKFUNC callback)
{
    kmiRegisterCallback(kmiHardwareResource, FATAL_ERROR_CALLBACK, callback, 0);
    return 0;
}

void kmiNullCallback0(void *argument)
{
}

void kmiNullCallback1(void *argument)
{
}

void kmiNullCallback2(void *argument)
{
}

void kmiNullCallback3(void *argument)
{
}

void kmiNullCallback4(void *argument)
{
}

void kmiNullCallback5(void *argument)
{
}

void kmiNullCallback6(void *argument)
{
}

void kmiNullCallback7(void *argument)
{
}

void kmiDefaultFatalErrorCallback(void *error)
{
    KMPACKEDARGB color;

    switch ((KMDWORD)error) {
    case 1:
        color.dwPacked = 0xff0000ff;
        break;
    case 2:
        color.dwPacked = 0xffff0000;
        break;
    case 3:
        color.dwPacked = 0xff00ff00;
        break;
    case 4:
        color.dwPacked = 0xffff00ff;
        break;
    }
    kmSetBorderColor(color);
    for (;;) {
    }
}
