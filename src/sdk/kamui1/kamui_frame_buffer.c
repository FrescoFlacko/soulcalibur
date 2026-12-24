/* @unit 8c23c0c0-8c23c3e0 @data 8c246790-8c2467c0 @fill 00:00:0900 @poolalign 32 @shc 5.1r08 -noloop -speed */
typedef unsigned int KMSTATUS;
typedef int KMINT32;
typedef int KMBOOLEAN;
typedef unsigned long KMDWORD;
typedef KMDWORD *PKMDWORD;
typedef void (*PKMCALLBACKFUNC)(void *pArgs);
typedef struct tagKMSURFACEDESC {
    KMDWORD SurfaceType;
    KMDWORD BitDepth;
    KMDWORD PixelFormat;
    union {
        KMDWORD USize;
        KMDWORD Width;
    } u0;
    union {
        KMDWORD VSize;
        KMDWORD Height;
    } u1;
    union {
        KMDWORD dwTextureSize;
        KMDWORD dwFrameBufferSize;
    } uSize;
    KMDWORD fSurfaceFlags;

    PKMDWORD pSurface;
    PKMDWORD pVirtual;
    PKMDWORD pPhysical;
} KMSURFACEDESC, *PKMSURFACEDESC;
typedef struct _tagKMCURRENTLISTSTATE {
    KMDWORD ListType;
    KMDWORD GlobalParamSize;
    KMDWORD Reserved0;
    KMDWORD VertexBank;
} KMCURRENTLISTSTATE, *PKMCURRENTLISTSTATE;
typedef struct _tagKMVERTEXBUFFDESC {
    PKMDWORD *pCurrentPtr;
    PKMDWORD pGlobalParam;
    PKMCURRENTLISTSTATE pCurrentListState;
    PKMDWORD **ppBuffer;
    KMDWORD fActiveList;
    KMDWORD Reserved1;
    KMDWORD Reserved2;
    KMDWORD Reserved3;
} KMVERTEXBUFFDESC, *PKMVERTEXBUFFDESC;
typedef enum {
    KM_LATENCYMODEL_3V = 0,
    KM_LATENCYMODEL_2V = 1
} KMLATENCYMODEL;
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

    SLOT_OVERFLOW = -3,
    SLOT_FREE = -1,
    SLOT_FILLING,
    SLOT_READY,
    SLOT_IN_TA,
    SLOT_TA_DONE,
    SLOT_RENDERING,
    SLOT_RENDERED,
    SLOT_SHOWN = 7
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
#define RUN_WAIT_VSYNC()                                       \
    kmiDeviceExtension.callback[WAIT_VSYNC_CALLBACK].function( \
        kmiDeviceExtension.callback[WAIT_VSYNC_CALLBACK].argument)
struct kmi_frame_request {
    PKMSURFACEDESC surface;
    KMDWORD width;
    KMDWORD height;
    KMBOOLEAN clear;
};
#define KMI_BUFFERS_VERTEX 1
#define KMI_BUFFERS_TA 2
struct kmi_system_config {
    PKMVERTEXBUFFDESC buffer;

    KMDWORD opaque;
    KMDWORD opaque_modifier;
    KMDWORD translucent;
    KMDWORD translucent_modifier;
    KMDWORD punchthrough;
    KMBOOLEAN strip_buffer;
    struct kmi_frame_request request[2];
    PKMSURFACEDESC front;
    PKMSURFACEDESC back;
    KMBOOLEAN wait_vsync;
    KMDWORD width;
    KMDWORD height;
    KMINT32 bytes_per_pixel;

    KMINT32 buffer_mode;

    KMDWORD ta_buffer_size;
    KMDWORD texture_size;
    KMDWORD frame_buffer_size;

    KMDWORD region_opb_size;
};
#define SOFT_RESET 0x008
#define TA_OL_BASE 0x124
#define TA_ISP_BASE 0x128
#define TA_OL_LIMIT 0x12c
#define TA_ISP_LIMIT 0x130
#define TA_LIST_INIT 0x144
#define TA_NEXT_OPB_INIT 0x164
extern volatile struct kmi_device_extension kmiDeviceExtension;
extern struct kmi_system_config kmiSystemConfig;

#define KMI_KEEP_FORMAT 0xff
/* the request kmCreateFrameBufferSurface fills next, 0 or 1 */
extern KMINT32 g_kmi_surface_request_index;

extern KMSTATUS kmiFBalloc(int size, PKMSURFACEDESC surface);
extern KMDWORD kmiAddSysConfigFlag(KMDWORD flag);
extern KMDWORD kmiGetSysConfigFlag(void);
extern int kmiCopyToPVRMemory(void *dst, void *src, KMDWORD size);
void kmiGetDisplayData(KMDWORD bpp, KMDWORD strip_buffer, KMDWORD height);
#define CLEAR_WORDS 640

KMSTATUS kmCreateFrameBufferSurface(PKMSURFACEDESC surface, KMINT32 width, KMINT32 height,
                                    KMBOOLEAN strip_buffer, KMBOOLEAN clear)
{
    KMDWORD row[CLEAR_WORDS];
    volatile KMDWORD requested_height = height;
    KMDWORD depth_code[6] = {1, 1, 1, 1, 2, 3};
    KMSTATUS status;
    KMDWORD i;

    kmiSystemConfig.request[g_kmi_surface_request_index].surface = surface;
    kmiSystemConfig.request[g_kmi_surface_request_index].width = width;
    kmiSystemConfig.request[g_kmi_surface_request_index].height = requested_height;
    kmiSystemConfig.strip_buffer = strip_buffer;
    kmiSystemConfig.request[g_kmi_surface_request_index].clear = clear;
    g_kmi_surface_request_index = (g_kmi_surface_request_index + 1) & 1;
    kmiDeviceExtension.strip_buffer = strip_buffer;
    if (kmiSystemConfig.buffer_mode) {
        kmiGetDisplayData(KMI_KEEP_FORMAT, strip_buffer, requested_height);
    }
    if (kmiGetSysConfigFlag() == 0x80000000) {
        status = kmiFBalloc(kmiSystemConfig.frame_buffer_size, surface);
        if (status) {
            return status;
        }
        surface->SurfaceType = 1;
        surface->BitDepth = depth_code[kmiDeviceExtension.bpp];
        surface->PixelFormat = kmiDeviceExtension.bpp;
        surface->u0.Width = kmiSystemConfig.width;
        surface->u1.Height = kmiSystemConfig.height;
        if (strip_buffer == 1) {
            surface->fSurfaceFlags = 1;
        } else {
            surface->fSurfaceFlags = 0;
        }
        if (clear == 1) {
            for (i = 0; i < CLEAR_WORDS; i++) {
                do { /* SHC regalloc barrier */
                    row[i] = 0;
                } while (0);
            }
            for (i = 0; i < surface->uSize.dwFrameBufferSize; i += sizeof(row)) {
                kmiCopyToPVRMemory((char *)surface->pSurface + i, &row, sizeof(row));
            }
        }
    } else {
        kmiAddSysConfigFlag(0x200);
    }
    return 0;
}

#define KMI_FLICKER_FREE                                    \
    ((kmiDeviceExtension.display_mode & 1) == 1         ? 0 \
     : (kmiDeviceExtension.display_mode & 0x2c) == 0x20 ? 1 \
                                                        : 0)

void kmiGetDisplayData(KMDWORD bpp, KMDWORD strip_buffer, KMDWORD height)
{
    KMDWORD bits_per_pixel[] = {16, 16, 16, 16, 24, 32};
    KMDWORD width;

    if (kmiDeviceExtension.video_mode == 1 || (kmiDeviceExtension.display_mode & 0x10)) {
        width = 640;
    } else {
        width = 320;
    }
    if (strip_buffer == 1) {
        height = (height + 31) & ~31UL;
        kmiDeviceExtension.fb_read_control = (kmiDeviceExtension.fb_read_control & 0xffa0ffff) |
                                             (strip_buffer << 22) | (((height / 32) & 31) << 16);
    } else if (kmiDeviceExtension.video_mode == 1) {
        height = 480;
    } else if (KMI_FLICKER_FREE) {
        height = 240;
    } else if (kmiDeviceExtension.display_mode & 0x20) {
        height = 480;
    } else {
        height = 240;
    }
    kmiSystemConfig.width = width;
    kmiSystemConfig.height = height;
    if (bpp != KMI_KEEP_FORMAT) {
        kmiSystemConfig.bytes_per_pixel = bits_per_pixel[bpp] >> 3;
    } else {
        kmiSystemConfig.bytes_per_pixel = bits_per_pixel[kmiDeviceExtension.bpp] >> 3;
    }
    kmiSystemConfig.frame_buffer_size =
        kmiSystemConfig.width * kmiSystemConfig.height * kmiSystemConfig.bytes_per_pixel;
}
