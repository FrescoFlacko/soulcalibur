/* @unit 8c224360-8c225c80 @data 8c245f40-8c245f6c @fill 00:00:0900 @poolalign 32 @shc 5.1r08 -noloop -speed */
/* Kamui renders and frame flips: buffer activation, sending the lists to the
 * tile accelerator, and rendering to the screen or into a texture. */
#define KMI_LISTS 5
typedef unsigned int KMSTATUS;
typedef int KMINT32;
typedef int KMBOOLEAN;
typedef unsigned int KMUINT32;
typedef unsigned long KMDWORD;
typedef KMDWORD *PKMDWORD;
typedef float KMFLOAT;
#define KMSTATUS_SUCCESS 0
#define KMSTATUS_NOT_ENOUGH_MEMORY 3
#define KMSTATUS_LAST_LIST_UNDER_DMA 13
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
#define KM_OPAQUE_POLYGON 0
#define KM_OPAQUE_MODIFIER 1
#define KM_TRANS_POLYGON 2
#define KM_TRANS_MODIFIER 3
#define KM_PUNCHTHROUGH_POLYGON 4
typedef struct _tagKMCURRENTLISTSTATE {
    KMDWORD ListType;
    KMDWORD GlobalParamSize;
    KMDWORD Reserved0;
    KMDWORD VertexBank;
} KMCURRENTLISTSTATE, *PKMCURRENTLISTSTATE;
struct kmi_list_bases;
typedef struct _tagKMVERTEXBUFFDESC {
    PKMDWORD *pCurrentPtr;
    PKMDWORD pGlobalParam;
    PKMCURRENTLISTSTATE pCurrentListState;
    struct kmi_list_bases **ppBuffer;
    KMDWORD Reserved0;
    KMDWORD Reserved1;
    KMDWORD Reserved2;
    KMDWORD Reserved3;
} KMVERTEXBUFFDESC, *PKMVERTEXBUFFDESC;
typedef enum {
    KM_DSPBPP_RGB565 = 0,
    KM_DSPBPP_RGB555 = 1,
    KM_DSPBPP_ARGB1555 = 3,
    KM_DSPBPP_RGB888 = 4,
    KM_DSPBPP_ARGB8888 = 5
} KMBPPMODE;
typedef struct tagKMVERTEX1 {
    KMDWORD ParamControlWord;
    KMFLOAT fX;
    KMFLOAT fY;
    union {
        KMFLOAT fZ;
        KMFLOAT fInvW;
    } u;
    KMFLOAT fBaseAlpha;
    KMFLOAT fBaseRed;
    KMFLOAT fBaseGreen;
    KMFLOAT fBaseBlue;
} KMVERTEX1, *PKMVERTEX1;
typedef enum { KM_LATENCYMODEL_3V = 0, KM_LATENCYMODEL_2V = 1 } KMLATENCYMODEL;
typedef enum {
    KM_VERTEXBUFMODEL_NORMAL = 0x00,
    KM_VERTEXBUFMODEL_NOBUF_OPAQUE = 0x20,
    KM_VERTEXBUFMODEL_NOBUF_OPAQUE_MODIFIER = 0x21,
    KM_VERTEXBUFMODEL_NOBUF_TRANS = 0x22,
    KM_VERTEXBUFMODEL_NOBUF_TRANS_MODIFIER = 0x23,
    KM_VERTEXBUFMODEL_NOBUF_PUNCH_THROUGH = 0x24
} KMVERTEXBUFMODEL;
#define KM_CONFIGFLAG_ENABLE_CLEAR_FRAMEBUFFER 0x00000001
#define KM_CONFIGFLAG_ENABLE_STRIPBUFFER 0x00000002
#define KM_CONFIGFLAG_ENABLE_2V_LATENCY 0x00000010
#define KM_CONFIGFLAG_NOWAITVSYNC 0x00000020
#define KM_CONFIGFLAG_USEDIRECTMODE 0x00010000
#define KM_CONFIGFLAG_NOWAIT_FINISH_TEXTUREDMA 0x00100000
typedef struct _tagKMSYSTEMCONFIGSTRUCT {
    KMDWORD dwSize;
    KMDWORD flags;
    PKMSURFACEDESC *ppSurfaceDescArray;
    KMUINT32 nNumOfFrameBuffer;
    KMUINT32 nWidth;
    KMUINT32 nHeight;
    KMBPPMODE nBpp;
    KMUINT32 nTextureMemorySize;
    PKMVERTEXBUFFDESC pBufferDesc;
    PKMDWORD pVertexBuffer;
    KMUINT32 nVertexBufferSize;
    KMFLOAT fBufferSize[5];
    KMDWORD reserved01;
    KMDWORD reserved02;
    KMDWORD reserved03;
    KMDWORD reserved04;
    KMDWORD reserved05;
    KMDWORD reserved06;
    KMDWORD reserved07;
    KMVERTEXBUFMODEL nVbufModel;
} KMSYSTEMCONFIGSTRUCT, *PKMSYSTEMCONFIGSTRUCT;
struct kmi_ta_layout {
    KMUINT32 region_array;
    KMUINT32 object_list;
    KMUINT32 isp_params;
    KMUINT32 tsp_params;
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

    KMUINT32 start;
    KMUINT32 region_base;
    KMDWORD reserved_08;
    KMUINT32 ol_base;
    KMUINT32 ol_limit;
    KMUINT32 next_opb_init;
    KMUINT32 isp_base;
    KMUINT32 isp_limit;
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
#define KMI_CAP_TWO_ENTRIES 0x20
#define KMI_CAP_DUMMY_OPAQUE 0x40
#define KMI_FRAME_SLOTS 4
struct kmi_list_start_row {
    KMDWORD *slot[KMI_FRAME_SLOTS];
};
union kmi_list_starts {
    struct kmi_list_start_row row[KMI_LISTS];
    struct {
        struct kmi_list_start_row opaque;
        struct kmi_list_start_row opaque_modifier;
        struct kmi_list_start_row translucent;
        struct kmi_list_start_row translucent_modifier;
        struct kmi_list_start_row punch_through;
    } list;
    KMDWORD *word[KMI_LISTS * KMI_FRAME_SLOTS];
};
struct kmi_list_size_row {
    KMUINT32 slot[KMI_FRAME_SLOTS];
};
union kmi_list_sizes {
    struct kmi_list_size_row row[KMI_LISTS];
    struct {
        struct kmi_list_size_row opaque;
        struct kmi_list_size_row opaque_modifier;
        struct kmi_list_size_row translucent;
        struct kmi_list_size_row translucent_modifier;
        struct kmi_list_size_row punch_through;
    } list;
    KMUINT32 word[KMI_LISTS * KMI_FRAME_SLOTS];
};

struct kmi_device_extension {
    struct kmi_version_info *version;
    KMDWORD core;

    KMDWORD capabilities;
    unsigned char reserved_00c[8];
    KMUINT32 memory_alignment;
    KMUINT32 texture_memory_size;
    KMDWORD texture_memory_size2;
    KMINT32 video_mode;
    KMINT32 display_mode;
    KMINT32 bpp;
    KMBOOLEAN dither;
    KMBOOLEAN anti_alias;

    KMUINT32 strip_buffer;
    KMINT32 level_adjust;
    KMINT32 skip_lines;
    KMUINT32 fb_width;
    KMDWORD fb_lines;
    KMUINT32 display_width;
    KMUINT32 display_height;

    KMINT32 offset_x;
    KMINT32 offset_y;
    KMINT32 origin_x;
    KMINT32 origin_y1;
    KMINT32 origin_y2;
    KMDWORD polling_ta;

    KMUINT32 ta_options;
    struct kmi_ta_layout ta_layout[2];
    KMDWORD bank_limit[2];
    KMDWORD isp_size;
    KMDWORD tsp_size;
    KMINT32 palette_mode;
    KMINT32 alpha_threshold;

    KMUINT32 background_packet[62];
    KMUINT32 background_size;
    KMUINT32 background_isp;
    KMUINT32 background_tsp;
    KMUINT32 background_texture;
    KMUINT32 background_skip;
    KMUINT32 background_depth;

    KMUINT32 background_tag;
    KMUINT32 background_base_color;
    KMUINT32 background_offset_color;

    KMINT32 regions_stale;

    KMUINT32 presort;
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

    KMUINT32 render_busy;
    KMINT32 ta_busy;
    unsigned char reserved_210[8];

    KMINT32 field_offset[2];
    unsigned char reserved_220[4];
    KMINT32 render_timeout;
    KMINT32 vertex_timeout;
    KMUINT32 vsync_timeout;

    struct kmi_callback callback[CALLBACKS];
    unsigned char reserved_278[4];

    void *stack_pointer;
    unsigned char reserved_280[0x20];
    KMBOOLEAN display_changed;
    KMDWORD reserved_2a4;

    KMUINT32 callback_pending;

    KMDWORD fb_clip_x;
    KMDWORD fb_clip_y;
    KMDWORD fb_burst_control;
    KMDWORD fb_read_size;
    KMUINT32 fb_write_stride;
    KMDWORD fb_read_control;
    KMUINT32 fb_write_control;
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
    KMUINT32 latency_model;
    unsigned char reserved_340[4];

    KMINT32 slot_state[4];

    KMINT32 write_slot;

    KMINT32 render_slot;

    KMINT32 ta_slot;

    KMDWORD lists_sent;

    KMDWORD lists_done;
    KMUINT32 vsync_count;

    KMINT32 flip_pending;

    KMUINT32 texture_render;

    KMUINT32 slots_held;

    union kmi_list_starts list_start;
    union kmi_list_sizes list_size;
    KMUINT32 vertex_buffer_model;
    KMDWORD vertex_buffer_list;
    KMDWORD flush_dma;

    KMUINT32 frame_dma;
    KMUINT32 frame_dma_wait;

    KMBOOLEAN common_modifier;
    PKMDWORD common_modifier_data;
    KMUINT32 common_modifier_size;
    void *vertex_base;
    KMUINT32 vertex_size;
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
    KMDWORD punch_through_opb;
    KMUINT32 list_limit[5];
};
#define RUN_WAIT_VSYNC()                                                        kmiDeviceExtension.callback[WAIT_VSYNC_CALLBACK].function(                  kmiDeviceExtension.callback[WAIT_VSYNC_CALLBACK].argument)
#define DMA_QUEUE_FULL 0x100
#define DMA_SOURCE_UP 0x10
#define KMI_CONFIG_VERTEX_BUFFER 0x100
#define KMI_CONFIG_ALL 0xb00
#define KMI_CONFIGURED 0x80000000
#include <machine.h>
#define NULL 0
#define TRUE 1
#define KMI_FRAME_TA 2
#define KMI_FRAME_WRITING 0
#define KMI_FRAME_QUEUED 1
#define KMI_FATAL_FLIP_TIMEOUT 4
#define KMI_WIDTH_640 0x10
#define KMI_HEIGHT_480 0x20
#define KM_VGA 1
#define KM_SURFACETYPE_TEXTURE 2
#define KMSTATUS_INVALID_SURFACE 14
#define KMSTATUS_INVALID_SURFACE_TYPE 15
#define KMSTATUS_INVALID_SURFACE_SIZE 16
#define KMI_DUMMY_OPAQUE 0x40
#define KMI_DMA_SOURCE_UP 0x10
#define KMI_DMA_QUEUE_FULL 0x100
#define KMI_FATAL_LIST_OVERFLOW 2
#define KMI_RESET_BEFORE_RENDER 0x10
#define KM_BITDEPTH_16 1
#define KM_SURFACEFLAGS_TWIDDLED 4
#define KM_SURFACEFLAGS_STRIDE 0x10
#define KM_PIXELFORMAT_MASK 0x38000000
#define KM_PIXELFORMAT_ARGB1555 0
#define KM_PIXELFORMAT_RGB565 0x08000000
#define KM_PIXELFORMAT_ARGB4444 0x10000000
#define KMSTATUS_INVALID_TEXTURE_TYPE 4
typedef KMUINT32 KMI_DMA_HANDLE;
typedef unsigned char KMBYTE;
struct kmi_interrupt_statistics {
    KMDWORD render_wait;
    KMDWORD ta_wait;
    KMDWORD render_timeouts;
    KMDWORD ta_timeouts;
    KMDWORD ol_overflow_wait;
    KMDWORD isp_overflow_wait;
    KMDWORD hold_wait;
    KMDWORD ol_overflows;
    KMDWORD isp_overflows;
    KMDWORD isp_current[2];
    KMDWORD list_max[KMI_LISTS];
    KMDWORD render_start;
    KMDWORD render_time;
    KMDWORD ta_start;
    KMDWORD ta_time;
};

#define KMI_SOFT_RESET 0x008
#define KMI_FB_READ_CONTROL 0x044
#define KMI_FB_WRITE_CONTROL 0x048
#define KMI_FB_WRITE_STRIDE 0x04c
#define KMI_FB_READ_SIZE 0x05c
#define KMI_FB_CLIP_X 0x068
#define KMI_FB_CLIP_Y 0x06c
#define KMI_SHADOW_SCALE 0x074
#define KMI_CULL_VALUE 0x078
#define KMI_BACKGROUND_DEPTH 0x088
#define KMI_BACKGROUND_TAG 0x08c
#define KMI_FOG_TABLE_COLOR 0x0b0
#define KMI_FOG_VERTEX_COLOR 0x0b4
#define KMI_FOG_DENSITY 0x0b8
#define KMI_FOG_CLAMP_MAX 0x0bc
#define KMI_FOG_CLAMP_MIN 0x0c0
#define KMI_HBLANK_INTERRUPT 0x0c8
#define KMI_TEXTURE_CONTROL 0x0e4
#define KMI_VIDEO_CONTROL 0x0e8
#define KMI_VIDEO_START_X 0x0ec
#define KMI_VIDEO_START_Y 0x0f0
#define KMI_SCALER_CONTROL 0x0f4
#define KMI_SYNC_STATUS 0x10c
#define KMI_TA_OL_BASE 0x124
#define KMI_TA_ISP_BASE 0x128
#define KMI_TA_OL_LIMIT 0x12c
#define KMI_TA_ISP_LIMIT 0x130
#define KMI_TA_LIST_INIT 0x144
#define KMI_TA_YUV_BASE 0x148
#define KMI_TA_YUV_CONTROL 0x14c
#define KMI_TA_NEXT_OPB_INIT 0x164
#define KMI_FOG_TABLE 0x200
struct kmi_frame_request {
    PKMSURFACEDESC surface;
    KMINT32 width;
    KMINT32 height;
    KMBOOLEAN clear;
};

struct kmi_system_config {
    PKMVERTEXBUFFDESC buffer;
    KMDWORD opaque_words;
    KMDWORD opaque_modifier_words;
    KMDWORD translucent_words;
    KMDWORD translucent_modifier_words;
    KMDWORD punch_through_words;
    KMBOOLEAN strip_buffer;
    struct kmi_frame_request frame[2];
    PKMSURFACEDESC front;
    PKMSURFACEDESC back;
    KMBOOLEAN vsync;
    KMINT32 width;
    KMINT32 height;
    KMINT32 bytes_per_pixel;
    
    KMINT32 mode;
#define KMI_NO_BUFFER 0
#define KMI_VERTEX_BUFFER 1
#define KMI_TA_BUFFER 2
    KMDWORD ta_bytes;
    KMUINT32 texture_words;
    KMDWORD frame_buffer_bytes;
    KMDWORD object_bytes;
};

struct kmi_list_bases {
    KMDWORD *opaque;
    KMDWORD *opaque_modifier;
    KMDWORD *translucent;
    KMDWORD *translucent_modifier;
    KMDWORD *punch_through;
};
#define QACR0 (*(volatile KMUINT32 *)0xff000038)
#define QACR1 (*(volatile KMUINT32 *)0xff00003c)
#define QACR_AREA_SHIFT 24
#define SQ_AREA 0xe0000000UL
#define SQ_OFFSET 0x03ffffff
#define SQ_BYTES 32
#define SQ_ADDRESS(address) (((KMUINT32)(address) & SQ_OFFSET) | SQ_AREA)
#define TCNT0 (*(volatile KMUINT32 *)0xffd8000c)

#define START_RENDER 0x014
#define PARAM_BASE 0x020
#define REGION_BASE 0x02c
#define FB_READ_START1 0x050
#define FB_READ_START2 0x054
#define FB_WRITE_START1 0x060
#define FB_WRITE_START2 0x064
#define RESET_TA 1
#define RESET_RENDERER 2
#define LIST_INIT_START 0x80000000
#define FB_PACK 7
#define FB_PACK_RGB565 1
#define FB_PACK_ARGB4444 2
#define FB_PACK_ARGB1555 3
#define TEXTURE_WRITE 0x01000000
#define STRIDE 0x1f
#define STRIDE_SHIFT 5
#define WRITE_STRIDE(texels) ((texels) << 4 >> 6)

#define TA_INPUT 0x10000000UL
#define END_OF_LIST 32
#define END_OF_LIST_WORDS 8
#define LIST_TYPE_SHIFT 24
#define LIST_TYPE_MASK 0x0f000000
#define LIST_TYPE_VALUE 7
#define PARA_POLYGON_WORD 0x80000000UL
#define WORD_BYTES 4
#define LIST_USED(list) ((1 << (list)) & kmiDeviceExtension.lists_used)
#define NOBUF 0x20
#define PIXEL_BYTES 2 /* a 16-bit pixel's bytes */
#define DEPTH_LOW_BITS 15
#define START_VALUE 0xffffffff

#define CONFIG_READY 0x80000000UL
#define CONFIG_ACTIVATED 0x800
#define CONFIG_COMPLETE 0xb00
#define RECOVERY_VBLANKS 20
#define NO_LIST 0xff
#define BEFORE_HOLD_TIMEOUT ((KMSTATUS)(-1))
#define AFTER_HOLD_TIMEOUT ((KMSTATUS)(-2))
#define RENDER_TIMEOUT ((KMSTATUS)(-3))

struct global_parameter {
    KMUINT32 control;
    KMUINT32 isp;
    KMUINT32 tsp;
    KMUINT32 texture;
    KMUINT32 reserved[4];
};
struct dummy_polygon {
    struct global_parameter header;
    KMVERTEX1 vertex[3];
};
struct texture_target {
    KMUINT32 control;
    KMUINT32 stride;
    KMUINT32 address;
    KMDWORD clip_x;
    KMDWORD clip_y;
    KMUINT32 unused;
};
extern volatile struct kmi_device_extension kmiDeviceExtension;
extern struct kmi_interrupt_statistics kmiIntStatisticData;
extern struct dummy_polygon kmiDummyOpaque;
extern struct kmi_system_config kmiSystemConfig;
KMDWORD kmiGetSysConfigFlag(void);
KMDWORD kmiAddSysConfigFlag(KMDWORD flags);
KMDWORD kmiSetSysConfigFlag(KMDWORD flags);
KMSTATUS kmiAllocSysConfig(KMINT32 mode);
void kmiMemCopy8(KMDWORD *dstPtr, const KMDWORD *SrcAdr, KMDWORD Size);
extern struct kmi_list_bases *kmiVertexBuff;
extern KMDWORD **kmiCurrentVertexBuff;
extern struct texture_target kmiTextureRenderParam;
extern KMUINT32 g_kamui_vertex_buffer_index;
extern KMINT32 g_kamui_direct_render_pending;
static const KMUINT32 k_kmi_ta_end_of_list[2] = {0, 0x40000000};
KMINT32 kmiWriteRegister(KMDWORD reg, KMDWORD value);
KMDWORD kmiReadRegister(KMDWORD reg);
void kmiMemCopy4(void *dst, const void *src, KMDWORD size);
void kmiFatalErrorEntry(KMDWORD code);
void kmiFlipVertexBuffer(KMDWORD bank);
KMSTATUS kmQueryFinishFlushVertexBuffer(void);
void kmiSetOpaqueDummy(void);
void kmiReqRestOfDMA(KMUINT32 skip);
void kmiStartRenderTextureEntry(struct texture_target *target);
KMSTATUS kmi_set_texture_render_format(PKMSURFACEDESC surface);
KMSTATUS kmSetPixelClipping(KMINT32 x0, KMINT32 y0, KMINT32 x1, KMINT32 y1);
#define EMPTY_POLYGON                                                          \
    {PARA_POLYGON_WORD,                                                        \
     0,                                                                        \
     0x00800400,                                                               \
     0,                                                                        \
     {0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff}}
void kmiSetOpaqueDummy(void)
{
    KMUINT32 address = (KMUINT32)kmiCurrentVertexBuff[KM_OPAQUE_POLYGON];
    register KMBYTE *source = (KMBYTE *)&kmiDummyOpaque;
    KMUINT32 queue;
    KMINT32 line;
    QACR0 = address >> QACR_AREA_SHIFT;
    QACR1 = address >> QACR_AREA_SHIFT;
    queue = SQ_ADDRESS(address);
    for (line = 0; line < (KMINT32)(sizeof(kmiDummyOpaque) / SQ_BYTES);
         line++) {
        kmiMemCopy8((KMDWORD *)queue, (const KMDWORD *)source, SQ_BYTES);
        prefetch((void *)queue);
        queue += SQ_BYTES;
        source += SQ_BYTES;
    }
    kmiCurrentVertexBuff[KM_OPAQUE_POLYGON] +=
        sizeof(struct dummy_polygon) / sizeof(KMDWORD);
}

KMSTATUS kmActivateFrameBuffer(PKMSURFACEDESC front, PKMSURFACEDESC back,
                               KMBOOLEAN strip_buffer, KMBOOLEAN vsync)
{
    KMSTATUS result = KMSTATUS_SUCCESS;
    if (front == NULL || back == NULL) {
        return KMSTATUS_INVALID_SURFACE;
    }
    kmiSystemConfig.front = front;
    kmiSystemConfig.back = back;
    kmiSystemConfig.vsync = vsync;
    kmiSystemConfig.strip_buffer = strip_buffer;
    kmiDeviceExtension.strip_buffer = strip_buffer;
    if (kmiGetSysConfigFlag() == CONFIG_READY) {
        if (front->fSurfaceFlags != back->fSurfaceFlags) {
            return KMSTATUS_INVALID_SURFACE_TYPE;
        }
        if (front->uSize.dwFrameBufferSize != back->uSize.dwFrameBufferSize) {
            return KMSTATUS_INVALID_SURFACE_SIZE;
        }
        kmiDeviceExtension.fb_start[0] = (KMUINT32)front->pSurface;
        kmiDeviceExtension.reserved_334[0] = 0;
        kmiDeviceExtension.fb_start[1] = (KMUINT32)back->pSurface;
        kmiDeviceExtension.reserved_334[1] = 0;
        kmiWriteRegister(FB_READ_START1, kmiDeviceExtension.fb_read_start1);
        kmiWriteRegister(FB_READ_START2, kmiDeviceExtension.fb_read_start1);
        kmiWriteRegister(FB_WRITE_START1, kmiDeviceExtension.fb_start[0]);
        kmiWriteRegister(FB_WRITE_START2, kmiDeviceExtension.fb_start[1]);
        kmiDeviceExtension.fb_read_start1 = kmiDeviceExtension.fb_start[0];
        kmiDeviceExtension.fb_read_start2 = kmiDeviceExtension.fb_start[1];
        if (strip_buffer == TRUE) {
            kmiDeviceExtension.field_offset[0] = 0;
            kmiDeviceExtension.field_offset[1] = 0;
            kmiWriteRegister(FB_READ_START1, kmiDeviceExtension.fb_read_start1);
            kmiWriteRegister(FB_READ_START2, kmiDeviceExtension.fb_read_start2);
        } else {
            kmiWriteRegister(FB_READ_START1, kmiDeviceExtension.fb_read_start1);
            kmiWriteRegister(FB_READ_START2, kmiDeviceExtension.fb_read_start1);
        }
        kmiDeviceExtension.display_changed = 1;
        kmiDeviceExtension.wait_vsync = vsync;
    } else if (kmiAddSysConfigFlag(CONFIG_ACTIVATED) == CONFIG_COMPLETE) {
        kmiSetSysConfigFlag(CONFIG_READY);
        result = kmiAllocSysConfig(kmiSystemConfig.mode);
    }
    return result;
}

#define WAIT_CALLBACK()                                                        \
    kmiDeviceExtension.callback[WAIT_VSYNC_CALLBACK].function(                 \
        kmiDeviceExtension.callback[WAIT_VSYNC_CALLBACK].argument)
#define WAIT_FOR(field, limit)                                                 \
    while (kmiDeviceExtension.field != 0) {                                    \
        WAIT_CALLBACK();                                                       \
        if (kmiDeviceExtension.vsync_count > (KMUINT32)(limit)) {              \
            timeout = 1;                                                       \
            break;                                                             \
        }                                                                      \
    }
#define SEND_DMA(source, size)                                                 \
    while (kmiDMAtoTARequest(TA_INPUT, (source), (size), KMI_DMA_SOURCE_UP,    \
                             &handle) == KMI_DMA_QUEUE_FULL) {                 \
    }
#define PROGRAM_TA(bank)                                                       \
    {                                                                          \
        kmiWriteRegister(KMI_SOFT_RESET, RESET_TA);                            \
        kmiWriteRegister(KMI_SOFT_RESET, 0);                                   \
        kmiWriteRegister(KMI_TA_OL_BASE,                                       \
                         kmiDeviceExtension.ta_bank[bank].ol_base);            \
        kmiWriteRegister(KMI_TA_OL_LIMIT,                                      \
                         kmiDeviceExtension.ta_bank[bank].ol_limit);           \
        kmiWriteRegister(KMI_TA_ISP_BASE,                                      \
                         kmiDeviceExtension.ta_bank[bank].isp_base);           \
        kmiWriteRegister(KMI_TA_ISP_LIMIT,                                     \
                         kmiDeviceExtension.ta_bank[bank].isp_limit);          \
        kmiWriteRegister(KMI_TA_NEXT_OPB_INIT,                                 \
                         kmiDeviceExtension.ta_bank[bank].next_opb_init);      \
        kmiWriteRegister(KMI_TA_LIST_INIT, LIST_INIT_START);                   \
        kmiReadRegister(KMI_TA_LIST_INIT);                                     \
    }
#define STARTS_AT(slot)                                                        \
    ((KMDWORD **)&kmiDeviceExtension.list_start.word[(slot)])
#define SIZES_AT(slot) ((KMUINT32 *)&kmiDeviceExtension.list_size.word[(slot)])

void kmiReqRestOfDMA(KMUINT32 skip)
{
    KMI_DMA_HANDLE *handle;
    KMUINT32 slot = kmiDeviceExtension.write_slot;
    KMDWORD **start;
    KMUINT32 *size;
    KMUINT32 list;
    start = STARTS_AT(slot);
    size = SIZES_AT(slot);
    for (list = 0; list < KMI_LISTS; list++) {
        if (*size != 0 && skip != list) {
            if (kmiDeviceExtension.common_modifier == TRUE &&
                (list == KM_OPAQUE_MODIFIER || list == KM_TRANS_MODIFIER)) {
                *kmiDeviceExtension.common_modifier_data =
                    (*kmiDeviceExtension.common_modifier_data &
                     ~LIST_TYPE_MASK) |
                    (list << LIST_TYPE_SHIFT);
                SEND_DMA(
                    (const KMDWORD *)kmiDeviceExtension.common_modifier_data,
                    kmiDeviceExtension.common_modifier_size);
            }
            SEND_DMA(*start, *size + END_OF_LIST);
        }
        size += KMI_FRAME_SLOTS;
        start += KMI_FRAME_SLOTS;
    }
}

KMSTATUS kmFlipFrameBuffer(void)
{
    KMI_DMA_HANDLE *handle;
    KMDWORD **start;
    KMUINT32 *size;
    KMUINT32 slot;
    KMBOOLEAN timeout;
    KMUINT32 bank;
    if (!g_kamui_direct_render_pending) {
        if (kmiDeviceExtension.latency_model == KM_LATENCYMODEL_3V) {
            kmiDeviceExtension.slot_state[kmiDeviceExtension.write_slot] =
                KMI_FRAME_QUEUED;
            kmiDeviceExtension.flip_pending = 1;
        } else {
            kmiIntStatisticData.ta_start = TCNT0;
            slot = kmiDeviceExtension.write_slot;
            kmiDeviceExtension.ta_slot = slot;
            kmiDeviceExtension.ta_busy = 1;
            kmiDeviceExtension.lists_done = 0;
            kmiDeviceExtension.lists_sent = kmiDeviceExtension.lists_used;
            kmiDeviceExtension.flip_pending = 1;
            kmiIntStatisticData.ta_wait = 0;
            kmiDeviceExtension.slot_state[slot] = KMI_FRAME_TA;
            if (kmiDeviceExtension.vertex_buffer_model & NOBUF) {
                QACR0 = TA_INPUT >> QACR_AREA_SHIFT;
                QACR1 = TA_INPUT >> QACR_AREA_SHIFT;
                kmiMemCopy4((void *)SQ_ADDRESS(TA_INPUT), &k_kmi_ta_end_of_list,
                            sizeof(k_kmi_ta_end_of_list[0]));
                prefetch((void *)SQ_ADDRESS(TA_INPUT));
                kmiReqRestOfDMA(kmiDeviceExtension.vertex_buffer_list);
            } else {
                start = STARTS_AT(kmiDeviceExtension.write_slot);
                size = SIZES_AT(kmiDeviceExtension.write_slot);
                size += kmiDeviceExtension.vertex_buffer_list * KMI_FRAME_SLOTS;
                start +=
                    kmiDeviceExtension.vertex_buffer_list * KMI_FRAME_SLOTS;
                SEND_DMA(*start, *size + END_OF_LIST);
                kmiReqRestOfDMA(kmiDeviceExtension.vertex_buffer_list);
            }
        }
    }
    kmiDeviceExtension.vsync_count = 0;
    timeout = 0;
    WAIT_FOR(flip_pending, kmiDeviceExtension.vertex_timeout +
                               kmiDeviceExtension.render_timeout + 1);
    if (timeout) {
        kmiDeviceExtension.render_busy = 0;
        kmiDeviceExtension.vsync_count = 0;
        timeout = 0;
        if (kmiDeviceExtension.flip_pending != 0) {
            do {
                WAIT_CALLBACK();
                if (kmiDeviceExtension.vsync_count > RECOVERY_VBLANKS) {
                    timeout = 1;
                    break;
                }
            } while (kmiDeviceExtension.flip_pending != 0);
        }
        if (timeout) {
            kmiFatalErrorEntry(KMI_FATAL_FLIP_TIMEOUT);
        }
    }
    kmiDeviceExtension.write_slot++;
    kmiDeviceExtension.write_slot &= KMI_FRAME_SLOTS - 1;
    kmiDeviceExtension.slot_state[kmiDeviceExtension.write_slot] =
        KMI_FRAME_WRITING;
    if (kmiDeviceExtension.latency_model == KM_LATENCYMODEL_2V ||
        g_kamui_direct_render_pending == 1) {
        bank = kmiDeviceExtension.write_slot & 1;
        PROGRAM_TA(bank);
        kmiDeviceExtension.lists_done = 0;
        kmiDeviceExtension.lists_sent = kmiDeviceExtension.lists_used;
        if (g_kamui_direct_render_pending != 0) {
            kmiDeviceExtension.ta_slot = kmiDeviceExtension.write_slot;
            kmiDeviceExtension.slot_state[kmiDeviceExtension.write_slot] =
                KMI_FRAME_TA;
            kmiDeviceExtension.ta_busy = 1;
            kmiDeviceExtension.slots_held = 1;
        }
    }
    return KMSTATUS_SUCCESS;
}

void kmiStartRenderTextureEntry(struct texture_target *target)
{
    KMINT32 bank;
    KMINT32 index;
    KMBOOLEAN timeout;
    kmiDeviceExtension.render_busy = 1;
    bank = kmiDeviceExtension.ta_slot & 1;
    if (kmiDeviceExtension.capabilities & KMI_RESET_BEFORE_RENDER) {
        kmiWriteRegister(KMI_SOFT_RESET, RESET_RENDERER);
        kmiWriteRegister(KMI_SOFT_RESET, 0);
    }
    index = bank;
    kmiWriteRegister(REGION_BASE,
                     kmiDeviceExtension.ta_bank[index].region_base);
    kmiWriteRegister(PARAM_BASE, kmiDeviceExtension.ta_bank[index].isp_base);
    kmiWriteRegister(FB_WRITE_START1, target->address);
    kmiWriteRegister(KMI_FB_WRITE_CONTROL, target->control);
    kmiWriteRegister(KMI_FB_WRITE_STRIDE, target->stride);
    kmiWriteRegister(KMI_FB_CLIP_X, target->clip_x);
    kmiWriteRegister(KMI_FB_CLIP_Y, target->clip_y);
    kmiDeviceExtension.vsync_count = 0;
    timeout = 0;
    WAIT_FOR(ta_busy, kmiDeviceExtension.vertex_timeout);
    if (timeout) {
        kmiWriteRegister(KMI_FB_WRITE_CONTROL,
                         kmiDeviceExtension.fb_write_control);
        kmiWriteRegister(KMI_FB_WRITE_STRIDE,
                         kmiDeviceExtension.fb_write_stride);
        kmiWriteRegister(KMI_FB_CLIP_X, kmiDeviceExtension.fb_clip_x);
        kmiWriteRegister(KMI_FB_CLIP_Y, kmiDeviceExtension.fb_clip_y);
        kmiDeviceExtension.ta_busy = 0;
        kmiDeviceExtension.texture_render = 0;
        kmiFlipVertexBuffer(g_kamui_vertex_buffer_index);
        return;
    }
    kmiWriteRegister(KMI_BACKGROUND_TAG, kmiDeviceExtension.background_tag);
    kmiWriteRegister(KMI_BACKGROUND_DEPTH,
                     kmiDeviceExtension.background_depth & ~DEPTH_LOW_BITS);
    kmiWriteRegister(START_RENDER, START_VALUE);
}

KMSTATUS kmi_set_texture_render_format(PKMSURFACEDESC surface)
{
    if ((surface->fSurfaceFlags & KM_SURFACEFLAGS_TWIDDLED) ||
        surface->BitDepth != KM_BITDEPTH_16) {
        return KMSTATUS_INVALID_TEXTURE_TYPE;
    }
    switch (surface->PixelFormat & KM_PIXELFORMAT_MASK) {
    case KM_PIXELFORMAT_ARGB1555:
        surface = (PKMSURFACEDESC)FB_PACK_ARGB1555;
        break;
    case KM_PIXELFORMAT_RGB565:
        surface = (PKMSURFACEDESC)FB_PACK_RGB565;
        break;
    case KM_PIXELFORMAT_ARGB4444:
        surface = (PKMSURFACEDESC)FB_PACK_ARGB4444;
        break;
    }
    kmiTextureRenderParam.control =
        (kmiDeviceExtension.fb_write_control & ~FB_PACK) | (KMUINT32)surface;
    return KMSTATUS_SUCCESS;
}
void kmiInitRenderer(void)
{
}

#define CLOSE_LIST(list)                                                       \
    {                                                                          \
        *size[list] =                                                          \
            (kmiCurrentVertexBuff[list] - *start[list]) * WORD_BYTES;          \
        kmiMemCopy4(kmiCurrentVertexBuff[list], k_kmi_ta_end_of_list,                      \
                    sizeof(k_kmi_ta_end_of_list[0]));                                      \
        kmiCurrentVertexBuff[list] += END_OF_LIST_WORDS;                       \
    }
#define UPDATE_LIST_MAX(list)                                                  \
    if (*size[list] > kmiIntStatisticData.list_max[list]) {                    \
        kmiIntStatisticData.list_max[list] = *size[list];                      \
    }
#define EMPTY_LIST(list)                                                       \
    {                                                                          \
        kmiMemCopy4(*start[list], &header, sizeof(header));                    \
        kmiMemCopy4(*start[list] + (sizeof(header) / sizeof(KMDWORD)),         \
                    k_kmi_ta_end_of_list, sizeof(k_kmi_ta_end_of_list[0]));                            \
        *size[list] = sizeof(header);                                          \
    }

KMSTATUS kmRender(void)
{
    KMDWORD **start[KMI_LISTS];
    KMUINT32 *size[KMI_LISTS];
    struct global_parameter header = EMPTY_POLYGON;
    KMUINT32 *control;
    KMUINT32 *queue;
    register KMUINT32 slot;
    KMDWORD ***opaque;
    KMDWORD ***translucent_modifier;
    KMINT32 list;
    KMINT32 replacement;
    if ((kmiDeviceExtension.capabilities & KMI_DUMMY_OPAQUE) &&
        kmiDeviceExtension.opaque_opb && kmiDeviceExtension.translucent_opb &&
        kmiDeviceExtension.presort) {
        kmiSetOpaqueDummy();
    }
    slot = kmiDeviceExtension.write_slot;
    start[KM_OPAQUE_POLYGON] =
        (KMDWORD **)&kmiDeviceExtension.list_start.list.opaque.slot[slot];
    opaque = &start[KM_OPAQUE_POLYGON];
    start[KM_OPAQUE_MODIFIER] = (KMDWORD **)&kmiDeviceExtension.list_start.list
                                    .opaque_modifier.slot[slot];
    start[KM_TRANS_POLYGON] =
        (KMDWORD **)&kmiDeviceExtension.list_start.list.translucent.slot[slot];
    start[KM_TRANS_MODIFIER] = (KMDWORD **)&kmiDeviceExtension.list_start.list
                                   .translucent_modifier.slot[slot];
    start[KM_PUNCHTHROUGH_POLYGON] = (KMDWORD **)&kmiDeviceExtension.list_start
                                         .list.punch_through.slot[slot];
    size[KM_OPAQUE_POLYGON] =
        (KMUINT32 *)&kmiDeviceExtension.list_size.list.opaque.slot[slot];
    size[KM_OPAQUE_MODIFIER] = (KMUINT32 *)&kmiDeviceExtension.list_size.list
                                   .opaque_modifier.slot[slot];
    size[KM_TRANS_POLYGON] =
        (KMUINT32 *)&kmiDeviceExtension.list_size.list.translucent.slot[slot];
    size[KM_TRANS_MODIFIER] = (KMUINT32 *)&kmiDeviceExtension.list_size.list
                                  .translucent_modifier.slot[slot];
    size[KM_PUNCHTHROUGH_POLYGON] =
        (KMUINT32 *)&kmiDeviceExtension.list_size.list.punch_through.slot[slot];
    **opaque = kmiVertexBuff->opaque;
    *start[KM_OPAQUE_MODIFIER] = kmiVertexBuff->opaque_modifier;
    translucent_modifier = &start[KM_TRANS_MODIFIER];
    *start[KM_TRANS_POLYGON] = kmiVertexBuff->translucent;
    **translucent_modifier = kmiVertexBuff->translucent_modifier;
    *start[KM_PUNCHTHROUGH_POLYGON] = kmiVertexBuff->punch_through;
    if (kmiDeviceExtension.latency_model == KM_LATENCYMODEL_3V) {
        for (list = 0; list < KMI_LISTS; list++) {
            if (LIST_USED(list)) {
                CLOSE_LIST(list);
            }
        }
        for (list = 0; list < KMI_LISTS; list++) {
            if (!LIST_USED(list)) {
                *size[list] = 0;
            }
        }
        for (list = 0, control = &header.control; list < KMI_LISTS; list++) {
            if (LIST_USED(list)) {
                UPDATE_LIST_MAX(list);
                if (*size[list] > kmiDeviceExtension.list_limit[list]) {
                    for (replacement = 0; replacement < KMI_LISTS;
                         replacement++) {
                        if (LIST_USED(replacement)) {
                            *control = (*control & ~LIST_TYPE_MASK) |
                                       (replacement << LIST_TYPE_SHIFT);
                            if (0) { /* SHC regalloc barrier */
                                header.control = ~LIST_TYPE_MASK;
                            }
                            EMPTY_LIST(replacement);
                        }
                    }
                    kmiFatalErrorEntry(KMI_FATAL_LIST_OVERFLOW);
                    break;
                }
            }
        }
    } else if (kmiDeviceExtension.vertex_buffer_model & NOBUF) {
        for (list = 0, control = &header.control; list < KMI_LISTS; list++) {
            if ((KMDWORD)list != kmiDeviceExtension.vertex_buffer_list) {
                if (LIST_USED(list)) {
                    CLOSE_LIST(list);
                    UPDATE_LIST_MAX(list);
                    if (*size[list] > kmiDeviceExtension.list_limit[list]) {
                        for (replacement = 0; replacement < KMI_LISTS;
                             replacement++) {
                            if ((KMDWORD)replacement !=
                                    kmiDeviceExtension.vertex_buffer_list &&
                                LIST_USED(replacement)) {
                                *control = (*control & ~LIST_TYPE_MASK) |
                                           (replacement << LIST_TYPE_SHIFT);
                                EMPTY_LIST(replacement);
                            } else {
                                *size[replacement] = 0;
                            }
                        }
                        kmiFatalErrorEntry(KMI_FATAL_LIST_OVERFLOW);
                        break;
                    }
                } else {
                    *size[list] = 0;
                }
            }
        }
        if (0) { /* SHC regalloc barrier */
            kmiMemCopy4(control, 0, 0);
        }
        if (kmiCurrentVertexBuff[kmiDeviceExtension.vertex_buffer_list] ==
            *start[kmiDeviceExtension.vertex_buffer_list]) {
            QACR0 = TA_INPUT >> QACR_AREA_SHIFT;
            QACR1 = TA_INPUT >> QACR_AREA_SHIFT;
            control = &header.control;
            *control =
                (*control & ~LIST_TYPE_MASK) |
                ((kmiDeviceExtension.vertex_buffer_list & LIST_TYPE_VALUE)
                 << LIST_TYPE_SHIFT);
            queue = (KMUINT32 *)SQ_ADDRESS(
                kmiCurrentVertexBuff[kmiDeviceExtension.vertex_buffer_list]);
            kmiMemCopy4(queue, &header, sizeof(header));
            prefetch(queue);
        }
    } else {
        kmQueryFinishFlushVertexBuffer();
        for (list = 0, control = &header.control; list < KMI_LISTS; list++) {
            CLOSE_LIST(list);
            if (!LIST_USED(list)) {
                *size[list] = 0;
            }
            if (LIST_USED(list)) {
                UPDATE_LIST_MAX(list);
                if (*size[list] > kmiDeviceExtension.list_limit[list]) {
                    for (replacement = 0; replacement < KMI_LISTS;
                         replacement++) {
                        if (LIST_USED(replacement)) {
                            *control = (*control & ~LIST_TYPE_MASK) |
                                       (replacement << LIST_TYPE_SHIFT);
                            EMPTY_LIST(replacement);
                        } else {
                            *size[replacement] = 0;
                        }
                    }
                    kmiFatalErrorEntry(KMI_FATAL_LIST_OVERFLOW);
                    break;
                }
            }
        }
    }
    g_kamui_direct_render_pending = 0;
    g_kamui_vertex_buffer_index = (g_kamui_vertex_buffer_index + 1) & 1;
    kmiFlipVertexBuffer(g_kamui_vertex_buffer_index);
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmRenderDirect(void)
{
    kmiDeviceExtension.flip_pending = 1;
    kmiDeviceExtension.slots_held = 0;
    g_kamui_direct_render_pending = 1;
    return (KMSTATUS)&g_kamui_direct_render_pending;
}

static const KMUINT32 texture_list_end = 0;

KMSTATUS kmRenderTexture(PKMSURFACEDESC surface)
{
    KMBYTE unused[32];
    KMDWORD saved_clip_y;
    KMDWORD saved_clip_x;
    KMUINT32 saved_tag;
    KMUINT32 *queue;
    register KMUINT32 slot;
    KMUINT32 bank;
    volatile KMBYTE *start;
    volatile KMBYTE *size;
    KMUINT32 list;
    KMSTATUS result;
    KMBOOLEAN timeout;
    
    void *stack;
    result = kmi_set_texture_render_format(surface);
    if (result != KMSTATUS_SUCCESS) {
        kmiFlipVertexBuffer(g_kamui_vertex_buffer_index);
        return result;
    }
    if (surface->fSurfaceFlags & KM_SURFACEFLAGS_STRIDE) {
        kmiTextureRenderParam.stride = WRITE_STRIDE(
            (kmiReadRegister(KMI_TEXTURE_CONTROL) & STRIDE) << STRIDE_SHIFT);
    } else {
        kmiTextureRenderParam.stride = WRITE_STRIDE(surface->u0.Width);
    }
    kmiTextureRenderParam.address = (KMUINT32)surface->pSurface | TEXTURE_WRITE;
    slot = kmiDeviceExtension.write_slot;
    bank = slot & 1;
    start = (volatile KMBYTE *)&kmiDeviceExtension + ((volatile KMBYTE *)&kmiDeviceExtension.list_start - (volatile KMBYTE *)&kmiDeviceExtension) + slot * 4;
    size = (volatile KMBYTE *)&kmiDeviceExtension + ((volatile KMBYTE *)&kmiDeviceExtension.list_size - (volatile KMBYTE *)&kmiDeviceExtension) + slot * 4;
    if (kmiDeviceExtension.latency_model == KM_LATENCYMODEL_3V) {
        kmiDeviceExtension.vsync_count = 0;
        timeout = 0;
        while (kmiDeviceExtension.ta_busy != 0) {
            WAIT_CALLBACK();
            if (kmiDeviceExtension.vsync_count >
                (KMUINT32)kmiDeviceExtension.vertex_timeout) {
                timeout = 1;
                                break;
            }
        }
        if (timeout) {
            kmiDeviceExtension.texture_render = 0;
            kmiDeviceExtension.ta_busy = 0;
            kmiFlipVertexBuffer(g_kamui_vertex_buffer_index);
            return BEFORE_HOLD_TIMEOUT;
        }
    }
    kmiDeviceExtension.list_start.list.opaque.slot[slot] =
        kmiVertexBuff->opaque;
    kmiDeviceExtension.list_start.list.opaque_modifier.slot[slot] =
        kmiVertexBuff->opaque_modifier;
    kmiDeviceExtension.list_start.list.translucent.slot[slot] =
        kmiVertexBuff->translucent;
    kmiDeviceExtension.list_start.list.translucent_modifier.slot[slot] =
        kmiVertexBuff->translucent_modifier;
    kmiDeviceExtension.list_start.list.punch_through.slot[slot] =
        kmiVertexBuff->punch_through;
    for (list = 0; list < KMI_LISTS; list++) {
        *(KMDWORD *)size = (kmiCurrentVertexBuff[list] - *(KMDWORD **)start) * 4;
        if (kmiDeviceExtension.latency_model == KM_LATENCYMODEL_3V ||
            list != kmiDeviceExtension.vertex_buffer_list) {
            if (LIST_USED(list)) {
                kmiMemCopy4(kmiCurrentVertexBuff[list], &texture_list_end,
                            sizeof(texture_list_end));
                kmiCurrentVertexBuff[list] += END_OF_LIST_WORDS;
                if (*(KMDWORD *)size > kmiDeviceExtension.list_limit[list]) {
                    kmiFatalErrorEntry(KMI_FATAL_LIST_OVERFLOW);
                }
            }
        }
        size += 16;
        start += 16;
    }
    saved_tag = kmiDeviceExtension.background_tag;
    kmiDeviceExtension.vsync_count = 0;
    timeout = 0;
    WAIT_FOR(render_busy, kmiDeviceExtension.render_timeout);
    if (timeout) {
        kmiDeviceExtension.ta_busy = 0;
        kmiFlipVertexBuffer(g_kamui_vertex_buffer_index);
        return BEFORE_HOLD_TIMEOUT;
    }
    kmiDeviceExtension.texture_render = 1;
    kmiDeviceExtension.ta_busy = 1;
    if (kmiDeviceExtension.latency_model == KM_LATENCYMODEL_3V) {
        PROGRAM_TA(bank);
    }
    kmiDeviceExtension.vsync_count = 0;
    timeout = 0;
    WAIT_FOR(render_busy, kmiDeviceExtension.render_timeout);
    if (timeout) {
        kmiDeviceExtension.texture_render = 0;
        kmiFlipVertexBuffer(g_kamui_vertex_buffer_index);
        return AFTER_HOLD_TIMEOUT;
    }
    kmiDeviceExtension.ta_slot = slot;
    kmiDeviceExtension.lists_sent = kmiDeviceExtension.lists_used;
    kmiDeviceExtension.lists_done = 0;
    if (kmiDeviceExtension.latency_model == KM_LATENCYMODEL_3V) {
        kmiReqRestOfDMA(NO_LIST);
    } else {
        QACR0 = TA_INPUT >> QACR_AREA_SHIFT;
        QACR1 = TA_INPUT >> QACR_AREA_SHIFT;
        queue = (KMUINT32 *)SQ_ADDRESS(
            kmiCurrentVertexBuff[kmiDeviceExtension.vertex_buffer_list]);
        kmiMemCopy4(queue, &texture_list_end, sizeof(texture_list_end));
        prefetch(queue);
        kmiReqRestOfDMA(kmiDeviceExtension.vertex_buffer_list);
    }
    saved_clip_x = kmiDeviceExtension.fb_clip_x;
    saved_clip_y = kmiDeviceExtension.fb_clip_y;
    kmSetPixelClipping(0, 0,
                       surface->u0.Width > kmiDeviceExtension.display_width
                           ? kmiDeviceExtension.display_width
                           : surface->u0.Width,
                       surface->u1.Height > kmiDeviceExtension.display_height
                           ? kmiDeviceExtension.display_height
                           : surface->u1.Height);
    kmiTextureRenderParam.clip_x = kmiDeviceExtension.fb_clip_x;
    kmiTextureRenderParam.clip_y = kmiDeviceExtension.fb_clip_y;
    kmiDeviceExtension.fb_clip_x = saved_clip_x;
    kmiDeviceExtension.fb_clip_y = saved_clip_y;
    kmiStartRenderTextureEntry(&kmiTextureRenderParam);
    kmiDeviceExtension.background_tag = saved_tag;
    kmiFlipVertexBuffer(g_kamui_vertex_buffer_index);
    if (kmiDeviceExtension.latency_model == KM_LATENCYMODEL_2V) {
        kmiDeviceExtension.vsync_count = 0;
        timeout = 0;
        WAIT_FOR(render_busy, kmiDeviceExtension.render_timeout);
        if (timeout) {
            kmiDeviceExtension.texture_render = 0;
            return RENDER_TIMEOUT;
        }
        PROGRAM_TA(bank);
    }
    g_kamui_direct_render_pending = 0;
    kmiDeviceExtension.stack_pointer = stack;
    return KMSTATUS_SUCCESS;
}

#define RETURN_TIMEOUT(field) return
KMSTATUS kmRenderTextureDirect(PKMSURFACEDESC surface)
{
    KMDWORD saved_clip_y;
    KMDWORD saved_clip_x;
    register KMUINT32 slot;
    KMSTATUS result;
    KMBOOLEAN timeout;
    result = kmi_set_texture_render_format(surface);
    if (result != KMSTATUS_SUCCESS) {
        kmiFlipVertexBuffer(g_kamui_vertex_buffer_index);
        return result;
    }
    kmiTextureRenderParam.stride = WRITE_STRIDE((KMUINT32)surface->u0.Width);
    kmiTextureRenderParam.address = (KMUINT32)surface->pSurface | TEXTURE_WRITE;
    slot = kmiDeviceExtension.write_slot;
    kmiDeviceExtension.vsync_count = 0;
    timeout = 0;
    WAIT_FOR(ta_busy, kmiDeviceExtension.vertex_timeout);
    if (timeout) {
        RETURN_TIMEOUT(vertex_timeout);
    }
    kmiDeviceExtension.vsync_count = 0;
    timeout = 0;
    WAIT_FOR(render_busy, kmiDeviceExtension.render_timeout);
    if (timeout) {
        kmiDeviceExtension.render_busy = 0;
        RETURN_TIMEOUT(render_timeout);
    }
    kmiDeviceExtension.texture_render = 1;
    saved_clip_x = kmiDeviceExtension.fb_clip_x;
    saved_clip_y = kmiDeviceExtension.fb_clip_y;
    kmSetPixelClipping(
        0, 0,
        (KMUINT32)surface->u0.Width > kmiDeviceExtension.display_width
            ? kmiDeviceExtension.display_width
            : (KMUINT32)surface->u0.Width,
        (KMUINT32)surface->u1.Height > kmiDeviceExtension.display_height
            ? kmiDeviceExtension.display_height
            : (KMUINT32)surface->u1.Height);
    kmiTextureRenderParam.clip_x = kmiDeviceExtension.fb_clip_x;
    kmiTextureRenderParam.clip_y = kmiDeviceExtension.fb_clip_y;
    kmiDeviceExtension.fb_clip_x = saved_clip_x;
    kmiDeviceExtension.fb_clip_y = saved_clip_y;
    kmiStartRenderTextureEntry(&kmiTextureRenderParam);
    timeout = kmiDeviceExtension.vsync_count = 0;
    WAIT_FOR(render_busy, kmiDeviceExtension.render_timeout);
    if (timeout) {
        kmiDeviceExtension.texture_render = 0;
        RETURN_TIMEOUT(render_timeout);
    }
    slot &= 1;
    PROGRAM_TA(slot);
    kmiDeviceExtension.lists_done = 0;
    kmiDeviceExtension.lists_sent = kmiDeviceExtension.lists_used;
    kmiDeviceExtension.ta_slot = kmiDeviceExtension.write_slot;
    kmiDeviceExtension.slots_held = kmiDeviceExtension.ta_busy = 1;
    kmiDeviceExtension.slot_state[kmiDeviceExtension.write_slot] = KMI_FRAME_TA;
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmSetFramebufferTexture(PKMSURFACEDESC surface)
{
    KMINT32 width;
    KMINT32 height;
    if (kmiDeviceExtension.video_mode == KM_VGA) {
        width = 640;
        height = 480;
    } else {
        if (kmiDeviceExtension.display_mode & KMI_WIDTH_640) {
            width = 640;
        } else {
            width = 320;
        }
        if (kmiDeviceExtension.display_mode & KMI_HEIGHT_480) {
            height = 480;
        } else {
            height = 240;
        }
    }
    switch (kmiDeviceExtension.bpp) {
    case KM_DSPBPP_ARGB1555:
        surface->BitDepth = KM_BITDEPTH_16;
        surface->PixelFormat = KM_PIXELFORMAT_ARGB1555;
        break;
    case KM_DSPBPP_RGB565:
        surface->BitDepth = KM_BITDEPTH_16;
        surface->PixelFormat = KM_PIXELFORMAT_RGB565;
        break;
    case KM_DSPBPP_RGB555:
        surface->BitDepth = KM_BITDEPTH_16;
        surface->PixelFormat = KM_PIXELFORMAT_ARGB1555;
        break;
    case KM_DSPBPP_ARGB8888:
    case KM_DSPBPP_RGB888:
    default:
        return KMSTATUS_INVALID_TEXTURE_TYPE;
        break;
    }
    surface->SurfaceType = KM_SURFACETYPE_TEXTURE;
    surface->u0.USize = 1024;
    surface->u1.VSize = 1024;
    surface->uSize.dwTextureSize = width * height * PIXEL_BYTES;
    surface->fSurfaceFlags = KM_SURFACEFLAGS_STRIDE;
    surface->pSurface =
        (KMDWORD *)(kmiDeviceExtension.fb_start[g_kamui_vertex_buffer_index] << 3);
    return KMSTATUS_SUCCESS;
}

void kmResetPointer(void)
{
    KMUINT32 bank;
    if (kmiDeviceExtension.latency_model == KM_LATENCYMODEL_2V) {
        bank = kmiDeviceExtension.write_slot & 1;
        PROGRAM_TA(bank);
        kmiDeviceExtension.lists_done = 0;
        kmiDeviceExtension.lists_sent = kmiDeviceExtension.lists_used;
    }
    kmiFlipVertexBuffer(g_kamui_vertex_buffer_index);
}
