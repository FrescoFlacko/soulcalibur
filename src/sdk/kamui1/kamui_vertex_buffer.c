/* @unit 8c228700-8c22a000 @data 8c24617c-8c2461ec @fill 00:00:0900 @poolalign 32 @shc 5.1r08 -noloop -speed */
/* Kamui vertex buffers and the system configuration that lays them out. A
 * vertex buffer holds its five lists in two banks (one under 2V latency). */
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

    KMUINT32 ta_options;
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
    KMINT32 ta_busy;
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

    KMDWORD texture_render;

    KMDWORD slots_held;

    union {
        PKMDWORD row[5][4];
        PKMDWORD word[20];
    } list_start;

    KMDWORD list_size[5][4];
    KMUINT32 vertex_buffer_model;
    KMDWORD vertex_buffer_list;
    KMDWORD flush_dma;

    KMINT32 frame_dma;
    KMUINT32 frame_dma_wait;

    KMBOOLEAN common_modifier;
    PKMDWORD common_modifier_data;
    KMDWORD common_modifier_size;
    void *vertex_base;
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
    KMDWORD punch_through_opb;
    KMUINT32 list_limit[5];
};
#define RUN_WAIT_VSYNC()                                                        kmiDeviceExtension.callback[WAIT_VSYNC_CALLBACK].function(                  kmiDeviceExtension.callback[WAIT_VSYNC_CALLBACK].argument)
#define DMA_QUEUE_FULL 0x100
#define DMA_SOURCE_UP 0x10
#define KMI_CONFIG_VERTEX_BUFFER 0x100
#define KMI_CONFIG_ALL 0xb00
#define KMI_CONFIGURED 0x80000000
#define KMI_LISTS 5
#define KMI_TA_ADDRESS_SHIFT 7
#define KMI_FRAME_FREE (-1)
#define KMI_FRAME_WRITING 0
#define KMI_FRAME_TA 2
#define KMI_FLUSH_ENTRY 0x20
#define KMI_DUMMY_OPAQUE 0x40
#define KMI_DMA_SOURCE_UP 0x10
#define KMI_DMA_QUEUE_FULL 0x100
#define KM_NOFOG 2
#define KM_MIPMAP_D_ADJUST_1_00 4
#define KM_VERTEXBUFMODEL_NOBUF_OPAQUE_POLYGON 0x20
#define KMI_SOFT_RESET 0x008
#define KMI_TA_OL_BASE 0x124
#define KMI_TA_ISP_BASE 0x128
#define KMI_TA_OL_LIMIT 0x12c
#define KMI_TA_ISP_LIMIT 0x130
#define KMI_TA_LIST_INIT 0x144
#define KMI_TA_NEXT_OPB_INIT 0x164
#define KMI_RESET_SLOTS() \
    kmiDeviceExtension.slot_state[0] = KMI_FRAME_WRITING; \
    kmiDeviceExtension.slot_state[1] = KMI_FRAME_FREE; \
    kmiDeviceExtension.slot_state[2] = KMI_FRAME_FREE; \
    kmiDeviceExtension.slot_state[3] = KMI_FRAME_FREE; \
    kmiDeviceExtension.write_slot = 0; \
    kmiDeviceExtension.render_slot = 0; \
    kmiDeviceExtension.ta_slot = 0
typedef KMUINT32 KMI_DMA_HANDLE;
struct kmi_global_header { KMDWORD word[16]; };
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
extern struct kmi_system_config kmiSystemConfig;
extern KMCURRENTLISTSTATE kmiCurrentListState;
extern struct kmi_list_bases *kmiVertexBuff;
extern KMDWORD **kmiCurrentVertexBuff;
extern KMDWORD **kmiDstVertexBuffer;

void kmiGetDisplayData(KMDWORD color, KMDWORD strip_buffer, KMDWORD height);

KMSTATUS kmActivateFrameBuffer(PKMSURFACEDESC front, PKMSURFACEDESC back,
                               KMBOOLEAN strip_buffer, KMBOOLEAN vsync);
KMDWORD **kmiGetDstVertexBuffer(void);
KMSTATUS kmCreateVertexBuffer(PKMVERTEXBUFFDESC desc, KMDWORD opaque,
                              KMDWORD opaque_modifier, KMDWORD translucent,
                              KMDWORD translucent_modifier);
KMSTATUS kmCreateTABuffer(PKMVERTEXBUFFDESC desc, KMDWORD ta_bytes);
KMSTATUS kmFlushVertexBuffer(KMINT32 list);

#define KM_LATENCYMODEL_3V 0
#define KM_LATENCYMODEL_2V 1
KMSTATUS kmChangeLatencyModel(KMUINT32 latency, KMINT32 model);
KMSTATUS kmChangeVertexOffset(KMINT32 list, KMDWORD offset);
KMSTATUS kmChangeVertexPCW(KMINT32 list, KMDWORD control, KMDWORD advance);
KMDWORD kmiChkActiveListType(KMDWORD opaque, KMDWORD opaque_modifier,
                             KMDWORD translucent, KMDWORD translucent_modifier,
                             KMDWORD punch_through);
KMDWORD kmiGetPackOBPParam(KMDWORD opaque, KMDWORD opaque_modifier,
                           KMDWORD translucent, KMDWORD translucent_modifier,
                           KMDWORD punch_through, KMDWORD direct);
void kmiGetNativeRegOBPSize(KMDWORD packed);
void kmiCopyDummyGlobalData(KMDWORD banks);
KMSTATUS kmiGetVertexBasePointer(KMDWORD opaque, KMDWORD opaque_modifier,
                                 KMDWORD translucent,
                                 KMDWORD translucent_modifier,
                                 KMDWORD punch_through, KMDWORD spare,
                                 KMDWORD banks);
KMDWORD kmiGetSysConfigFlag(void);
KMDWORD kmiAddSysConfigFlag(KMDWORD flags);
KMDWORD kmiSetSysConfigFlag(KMDWORD flags);
KMSTATUS kmiAllocSysConfig(KMINT32 mode);
void kmiFlipVertexBuffer(KMDWORD bank);
KMSTATUS kmQueryFinishFlushVertexBuffer(void);

extern volatile struct kmi_device_extension kmiDeviceExtension;
extern struct kmi_global_header kmiGlobalWork[1];
extern KMDWORD kmiCurrentListType;
extern struct kmi_list_bases *kmiVertexBasePointers[2];
extern struct kmi_list_bases kmiVertexListBases[2];
extern KMDWORD *kmiVertexBufferBase[KMI_LISTS];
extern KMDWORD *kmiVertexBufferStart[KMI_LISTS];
extern KMDWORD kmiTABufferBlock[2];
extern KMDWORD kmiVertexStartOffset[KMI_LISTS];
extern KMDWORD g_kmi_sys_config_flags;
extern KMDWORD g_kmi_ta_started;
KMUINT32 kmiDMAtoTARequest(KMDWORD target, const KMDWORD *source, KMUINT32 size, KMDWORD flags, KMI_DMA_HANDLE **handle);
KMINT32 kmiQueryFinishDMA(KMI_DMA_HANDLE handle);
void kmiSetTAEnvironment(KMUINT32 region, KMUINT32 objects, KMUINT32 isp, KMUINT32 tsp, KMUINT32 options, KMUINT32 buffer);
KMINT32 kmiWriteRegister(KMDWORD reg, KMDWORD value);
KMDWORD kmiReadRegister(KMDWORD reg);
KMDWORD kmiGetProfileInt(const char *section, const char *key, KMDWORD fallback);
void kmiMemCopy8(KMDWORD *dstPtr, const KMDWORD *SrcAdr, KMDWORD Size);
void kmiMemCopy4(void *dst, const void *src, KMDWORD size);
KMSTATUS kmiFBinit(void);
KMSTATUS kmiTAallocEx(KMINT32 bytes, KMDWORD *first, KMDWORD *second);
KMSTATUS kmiFBfreeEx(KMDWORD first, KMDWORD second);
KMSTATUS kmCreateFrameBufferSurface(PKMSURFACEDESC surface, KMINT32 width, KMINT32 height, KMBOOLEAN strip_buffer, KMBOOLEAN clear);
void kmiDiscardRenderPipeline(void);
KMDWORD kmGetCurrentVertexOffset(KMINT32 ListType);
#define CONFIG_READY 0x80000000UL
#define CONFIG_VERTEX 0x100
#define CONFIG_COMPLETE 0xb00
#define TA_BYTES_LIMIT 0x200000
#define VERTEX_WORDS_LEAST 0x10000
#define TA_INPUT 0x10000000UL
#define LIST_HEADER_WORDS 8
#define LIST_SPARE_WORDS 16
#define CREATE_LISTS 4
#define NOBUF_MODEL(list) (KM_VERTEXBUFMODEL_NOBUF_OPAQUE_POLYGON + (list))
#define MODEL_LIST 15
#define DUMMY_OPAQUE_WORDS 32
#define DUMMY_OPAQUE_SHARE                                                     \
    (LIST_HEADER_WORDS + DUMMY_OPAQUE_WORDS + LIST_SPARE_WORDS)
#define CURRENT_COLOR 255
#define WAIT_VBLANKS 10

#define OPB_NONE 0
#define OPB_8 1
#define OPB_16 2
#define OPB_32 3
#define OPB_WORDS {0, 8, 16, 32}
#define OPB_CODE 3
#define OPB_SHIFT(list) (17 + (2 * (list)))
#define OPB_DOWNWARD 0x10000
#define WORD_BYTES 4
#define REGION_ENTRY_BYTES 24

#define PARA_POLYGON_WORD 0x80000000UL
#define LIST_TYPE_SHIFT 24
#define HEADER_CONTROL(list)                                                   \
    (PARA_POLYGON_WORD | ((KMDWORD)(list) << LIST_TYPE_SHIFT))
#define TSP_FOG_SHIFT 22
#define TSP_MIPMAP_SHIFT 8
#define HEADER_TSP                                                             \
    (((KMDWORD)KM_NOFOG << TSP_FOG_SHIFT) |                                    \
     ((KMDWORD)KM_MIPMAP_D_ADJUST_1_00 << TSP_MIPMAP_SHIFT))

#define RESET_TA 1
#define LIST_INIT_START 0x80000000

/* SHC regalloc barriers: neither emits code, but each use is needed to match. */
#define EMPTY_LOOP()                                                           \
    do {                                                                       \
    } while (0)
#define DEAD_TEST(x)                                                           \
    if (0) {                                                                   \
        if (x) {                                                               \
        }                                                                      \
    }

#define SET_TA_LAYOUT(options)                                                 \
    kmiDeviceExtension.ta_buffer_size = kmiSystemConfig.ta_bytes;              \
    kmiSetTAEnvironment(                                                       \
        kmiDeviceExtension.ta_layout[0].region_array >> KMI_TA_ADDRESS_SHIFT,  \
        kmiDeviceExtension.ta_layout[0].object_list >> KMI_TA_ADDRESS_SHIFT,   \
        kmiDeviceExtension.ta_layout[0].isp_params >> KMI_TA_ADDRESS_SHIFT,    \
        kmiDeviceExtension.ta_layout[0].tsp_params >> KMI_TA_ADDRESS_SHIFT,    \
        (options), 0)
#define START_TA()                                                             \
    g_kmi_ta_started = 1;                                                       \
    kmiDeviceExtension.ta_slot = kmiDeviceExtension.write_slot;                \
    kmiDeviceExtension.slot_state[kmiDeviceExtension.write_slot] =             \
        KMI_FRAME_TA;                                                          \
    kmiDeviceExtension.ta_busy = 0;                                            \
    kmiDeviceExtension.flip_pending = 1

#define SET_STARTS()                                                           \
    kmiVertexBufferBase[0] = kmiVertexListBases[0].opaque;                                    \
    kmiVertexBufferBase[1] = kmiVertexListBases[0].opaque_modifier;                           \
    kmiVertexBufferBase[2] = kmiVertexListBases[0].translucent;                               \
    kmiVertexBufferBase[3] = kmiVertexListBases[0].translucent_modifier
#define INIT_CURSORS(list_count, banks)                                        \
    for (i = 0; i < (list_count); i++)                                         \
        kmiVertexBufferStart[i] = kmiVertexBufferBase[i];                                      \
    kmiCurrentListState.ListType = 0;                                          \
    kmiCurrentListState.GlobalParamSize = 0;                                   \
    kmiCurrentListState.Reserved0 = 0;                                         \
    kmiCurrentListState.VertexBank = 0;                                        \
    kmiVertexBuff = kmiVertexListBases;                                                \
    kmiCurrentVertexBuff = kmiVertexBufferBase;                                       \
    for (i = 0; i < (banks); i++)                                              \
        kmiVertexBasePointers[i] = &kmiVertexListBases[i];                                     \
    kmiCopyDummyGlobalData(banks);                                             \
    for (i = 0; i < (list_count); i++)                                         \
    kmiCurrentVertexBuff[i] += kmiVertexStartOffset[i]
#define SET_DESCRIPTOR(desc)                                                   \
    (desc)->pCurrentPtr = kmiVertexBufferBase;                                        \
    (desc)->pGlobalParam = (KMDWORD *)kmiGlobalWork;                           \
    (desc)->pCurrentListState = &kmiCurrentListState;                          \
    (desc)->ppBuffer = kmiVertexBasePointers
#define RESERVE_SPARE(count)                                                   \
    if (sizes[0])                                                              \
        sizes[0] -= LIST_SPARE_WORDS;                                          \
    for (i = 1; i < (count); i++) {                                            \
        if (sizes[i])                                                          \
            sizes[i] -= LIST_SPARE_WORDS;                                      \
    }
#define STORE_LIST_SIZES()                                                     \
    kmiSystemConfig.opaque_words = sizes[0];                                   \
    kmiSystemConfig.opaque_modifier_words = sizes[1];                          \
    kmiSystemConfig.translucent_words = sizes[2];                              \
    kmiSystemConfig.translucent_modifier_words = sizes[3]
#define TA_LIST_MASKS(desc, sizes)                                             \
    (sizes)[0] = (desc)->Reserved0 & (1 << KM_OPAQUE_POLYGON);                 \
    (sizes)[1] = (desc)->Reserved0 & (1 << KM_OPAQUE_MODIFIER);                \
    (sizes)[2] = (desc)->Reserved0 & (1 << KM_TRANS_POLYGON);                  \
    (sizes)[3] = (desc)->Reserved0 & (1 << KM_TRANS_MODIFIER)

KMDWORD **kmiGetDstVertexBuffer(void)
{
    return &kmiCurrentVertexBuff[kmiCurrentListType];
}
KMSTATUS kmCreateVertexBuffer(PKMVERTEXBUFFDESC desc, KMDWORD opaque,
                              KMDWORD opaque_modifier, KMDWORD translucent,
                              KMDWORD translucent_modifier)
{
    KMDWORD result = 0;
    KMDWORD total;
    KMDWORD sizes[CREATE_LISTS];
    KMDWORD unread_words[4] = OPB_WORDS;
    KMDWORD i;
    KMDWORD banks = 2;
    KMDWORD lists;
    KMDWORD words;
    KMDWORD options;
    KMSTATUS status;
    KMDWORD available;
    kmiSystemConfig.mode = KMI_VERTEX_BUFFER;
    if (kmiDeviceExtension.capabilities & KMI_DUMMY_OPAQUE) {
        opaque += DUMMY_OPAQUE_WORDS;
    }
    DEAD_TEST(opaque_modifier);
    kmiSystemConfig.buffer = desc;
    kmiSystemConfig.opaque_words = opaque;
    kmiSystemConfig.opaque_modifier_words = opaque_modifier;
    kmiSystemConfig.translucent_words = translucent;
    DEAD_TEST(translucent_modifier);
    kmiSystemConfig.translucent_modifier_words = translucent_modifier;
    if (kmiGetSysConfigFlag() == CONFIG_READY) {
        lists = kmiChkActiveListType(opaque, opaque_modifier, translucent,
                                     translucent_modifier, 0);
        desc->Reserved0 = kmiDeviceExtension.lists_used;
        g_kmi_ta_started = 0;
        for (i = 0; i < CREATE_LISTS; i++) {
            kmiVertexStartOffset[i] = 0;
        }
        options = kmiGetPackOBPParam(opaque, opaque_modifier, translucent,
                                     translucent_modifier, 0, 0);
        kmiGetNativeRegOBPSize(options);
        total = opaque + opaque_modifier + translucent;
        total += translucent_modifier;
        words = total + (lists * LIST_HEADER_WORDS) + 160;
        sizes[0] = opaque;
        sizes[1] = opaque_modifier;
        sizes[2] = translucent;
        sizes[3] = translucent_modifier;
        RESERVE_SPARE(CREATE_LISTS);
        STORE_LIST_SIZES();
        opaque = sizes[0];
        opaque_modifier = sizes[1];
        translucent = sizes[2];
        translucent_modifier = sizes[3];
        if (kmiDeviceExtension.latency_model == KM_LATENCYMODEL_2V) {
            banks = 1;
        }
        status = kmiGetVertexBasePointer(opaque, opaque_modifier, translucent,
                                         translucent_modifier, 0, words, banks);
        if (status) {
            return status;
        }
        kmiGetDisplayData(CURRENT_COLOR, kmiSystemConfig.strip_buffer,
                          kmiSystemConfig.frame[0].height);
        if (total < VERTEX_WORDS_LEAST) {
            total = VERTEX_WORDS_LEAST;
        }
        kmiSystemConfig.ta_bytes =
            (total * WORD_BYTES) + kmiSystemConfig.object_bytes;
        available = TA_BYTES_LIMIT - kmiSystemConfig.frame_buffer_bytes;
        if (kmiSystemConfig.ta_bytes > available) {
            kmiSystemConfig.ta_bytes = available;
        }
        result = kmiTAallocEx(kmiSystemConfig.ta_bytes, &kmiTABufferBlock[0],
                              &kmiTABufferBlock[1]);
        if (result) {
            return result;
        }
        SET_TA_LAYOUT(options & ~kmiSystemConfig.strip_buffer);
        SET_STARTS();
        EMPTY_LOOP();
        INIT_CURSORS(CREATE_LISTS, banks);
        SET_DESCRIPTOR(desc);
    } else if (kmiAddSysConfigFlag(CONFIG_VERTEX) == CONFIG_COMPLETE) {
        kmiSetSysConfigFlag(CONFIG_READY);
        result = kmiAllocSysConfig(kmiSystemConfig.mode);
    }
    return result;
}

void kmiFlipVertexBuffer(KMDWORD bank)
{
    KMDWORD i;
    if (kmiDeviceExtension.latency_model != KM_LATENCYMODEL_2V) {
        kmiVertexBuff = &kmiVertexListBases[bank];
    } else {
        kmiVertexBuff = &kmiVertexListBases[0];
    }
    kmiCurrentVertexBuff[0] = kmiVertexBuff->opaque;
    kmiCurrentVertexBuff[1] = kmiVertexBuff->opaque_modifier;
    kmiCurrentVertexBuff[2] = kmiVertexBuff->translucent;
    kmiCurrentVertexBuff[3] = kmiVertexBuff->translucent_modifier;
    kmiCurrentVertexBuff[4] = kmiVertexBuff->punch_through;
    for (i = 0; i < KMI_LISTS; i++) {
        kmiVertexBufferStart[i] = kmiCurrentVertexBuff[i];
    }
    kmiCurrentListState.VertexBank = bank & 1;
    for (i = 0; i < KMI_LISTS; i++) {
        kmiCurrentVertexBuff[i] += kmiVertexStartOffset[i];
    }
}

KMSTATUS kmFlushVertexBuffer(KMINT32 list)
{
    KMI_DMA_HANDLE *handle;
    KMUINT32 bytes =
        (kmiCurrentVertexBuff[list] - kmiVertexBufferStart[list]) * sizeof(KMDWORD);
    EMPTY_LOOP();
    while (kmiDMAtoTARequest(TA_INPUT, kmiVertexBufferStart[list], bytes,
                             KMI_DMA_SOURCE_UP,
                             &handle) == KMI_DMA_QUEUE_FULL) {
    }
    kmiCurrentVertexBuff[list] = kmiVertexBufferStart[list] + kmiVertexStartOffset[list];
    kmiDeviceExtension.flush_dma = *handle;
    return KMSTATUS_SUCCESS;
}
KMSTATUS kmQueryFinishFlushVertexBuffer(void)
{
    if (kmiQueryFinishDMA(kmiDeviceExtension.flush_dma) != 1) {
        return KMSTATUS_LAST_LIST_UNDER_DMA;
    }
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmCreateTABuffer(PKMVERTEXBUFFDESC desc, KMDWORD ta_bytes)
{
    KMDWORD sizes[CREATE_LISTS];
    KMDWORD options;
    KMDWORD available;
    KMSTATUS result;
    kmiSystemConfig.mode = KMI_TA_BUFFER;
    kmiSystemConfig.buffer = desc;
    kmiSystemConfig.ta_bytes = ta_bytes;
    if (kmiGetSysConfigFlag() == CONFIG_READY) {
        START_TA();
        TA_LIST_MASKS(desc, sizes);
        kmiChkActiveListType(sizes[0], sizes[1], sizes[2], sizes[3], 0);
        options =
            kmiGetPackOBPParam(sizes[0], sizes[1], sizes[2], sizes[3], 0, 1);
        kmiGetNativeRegOBPSize(options);
        kmiSystemConfig.ta_bytes = kmiSystemConfig.ta_bytes >> 1;
        kmiGetDisplayData(CURRENT_COLOR, kmiSystemConfig.strip_buffer,
                          kmiSystemConfig.frame[0].height);
        available = TA_BYTES_LIMIT - kmiSystemConfig.frame_buffer_bytes;
        if (kmiSystemConfig.ta_bytes > available) {
            kmiSystemConfig.ta_bytes = available;
        }
        result = kmiTAallocEx(kmiSystemConfig.ta_bytes, &kmiTABufferBlock[0],
                              &kmiTABufferBlock[1]);
        if (result) {
            return result;
        }
        SET_TA_LAYOUT(options & ~kmiSystemConfig.strip_buffer);
        kmiDeviceExtension.ta_busy = 1;
    } else if (kmiAddSysConfigFlag(CONFIG_VERTEX) == CONFIG_COMPLETE) {
        kmiSetSysConfigFlag(CONFIG_READY);
        result = kmiAllocSysConfig(kmiSystemConfig.mode);
    }
    return result;
}

KMSTATUS kmDiscardVertexBuffer(PKMVERTEXBUFFDESC pBufferDesc)
{
    KMSTATUS result;
    KMINT32 i;
    EMPTY_LOOP();
    result = kmiFBfreeEx(kmiTABufferBlock[0], kmiTABufferBlock[1]);
    if (result) {
        return result;
    }
    for (i = 0; i < KMI_LISTS; i++) {
        kmiVertexStartOffset[i] = 0;
    }
    return KMSTATUS_SUCCESS;
}

#define WAIT_IDLE(field)                                                       \
    kmiDeviceExtension.vsync_count = 0;                                        \
    while (kmiDeviceExtension.field) {                                         \
        kmiDeviceExtension.callback[WAIT_VSYNC_CALLBACK].function(             \
            kmiDeviceExtension.callback[WAIT_VSYNC_CALLBACK].argument);        \
        if (kmiDeviceExtension.vsync_count > WAIT_VBLANKS)                     \
            break;                                                             \
    }
KMSTATUS kmChangeLatencyModel(KMUINT32 latency, KMINT32 model)
{
    WAIT_IDLE(ta_busy);
    kmiDeviceExtension.latency_model = latency;
    kmiDeviceExtension.vertex_buffer_model = model;
    kmiDeviceExtension.vertex_buffer_list = model & MODEL_LIST;
    KMI_RESET_SLOTS();
    return KMSTATUS_SUCCESS;
}

KMDWORD kmGetCurrentVertexOffset(KMINT32 ListType)
{
    return kmiCurrentVertexBuff[ListType] - kmiVertexBufferStart[ListType];
}
KMSTATUS kmChangeVertexOffset(KMINT32 list, KMDWORD offset)
{
    kmiCurrentVertexBuff[list] = kmiVertexBufferStart[list] + offset;
    return KMSTATUS_SUCCESS;
}
KMSTATUS kmChangeVertexPCW(KMINT32 list, KMDWORD control, KMDWORD advance)
{
    kmiDstVertexBuffer = &kmiCurrentVertexBuff[list];
    kmiMemCopy8(*kmiDstVertexBuffer, &control, sizeof(control));
    *kmiDstVertexBuffer += advance;
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmSetSystemConfiguration(PKMSYSTEMCONFIGSTRUCT setup)
{
    KMFLOAT percent[KMI_LISTS];
    KMFLOAT total_percent = 0;
    KMDWORD banks = 2;
    KMDWORD clear;
    KMDWORD strips;
    KMDWORD sync;
    KMDWORD available;
    KMDWORD i;
    KMDWORD total;
    KMDWORD largest_list;
    KMDWORD sizes[KMI_LISTS];
    KMDWORD buffers[2];
    KMDWORD direct_sizes[KMI_LISTS];
    KMDWORD options;
    KMDWORD *opaque;
    KMDWORD *opaque_modifier;
    KMDWORD *translucent;
    KMDWORD *translucent_modifier;
    KMDWORD *punch_through;
    long largest;
    KMDWORD excess;
    KMDWORD *size;
    KMSTATUS result;

    kmiFBinit();
    kmiDiscardRenderPipeline();
    EMPTY_LOOP();
    kmiSystemConfig.mode = KMI_NO_BUFFER;
    if (setup->flags & KM_CONFIGFLAG_ENABLE_CLEAR_FRAMEBUFFER) {
        clear = 1;
    } else {
        clear = 0;
    }
    if (setup->flags & KM_CONFIGFLAG_NOWAITVSYNC) {
        sync = 0;
    } else {
        sync = 1;
    }
    if (setup->flags & KM_CONFIGFLAG_ENABLE_STRIPBUFFER) {
        strips = 1;
    } else {
        strips = 0;
    }
    if (setup->flags & KM_CONFIGFLAG_NOWAIT_FINISH_TEXTUREDMA) {
        kmiDeviceExtension.frame_dma_wait = 0;
    } else {
        kmiDeviceExtension.frame_dma_wait = 1;
    }
    kmiGetDisplayData(CURRENT_COLOR, strips, setup->nHeight);
    if (!(setup->flags & KM_CONFIGFLAG_USEDIRECTMODE)) {
        g_kmi_ta_started = 0;
        if (setup->flags & KM_CONFIGFLAG_ENABLE_2V_LATENCY) {
            kmiDeviceExtension.latency_model = KM_LATENCYMODEL_2V;
            kmiDeviceExtension.frame_dma_wait = 1;
        } else {
            kmiDeviceExtension.latency_model = KM_LATENCYMODEL_3V;
        }
        kmChangeLatencyModel(kmiDeviceExtension.latency_model,
                             setup->nVbufModel);
        available = setup->nVertexBufferSize;
        kmiDeviceExtension.vertex_base = setup->pVertexBuffer;
        if ((KMDWORD)kmiDeviceExtension.vertex_base & 31) {
            available -= 32 - ((KMDWORD)kmiDeviceExtension.vertex_base & 31);
            kmiDeviceExtension.vertex_base =
                (void *)(((KMDWORD)kmiDeviceExtension.vertex_base + 31) & ~31);
        }
        if (kmiDeviceExtension.latency_model == KM_LATENCYMODEL_3V) {
            available >>= 1;
        }
        for (i = 0; i < KMI_LISTS; i++) {
            sizes[i] = 0;
        }
        for (i = 0; i < KMI_LISTS; i++) {
            total_percent += setup->fBufferSize[i];
        }
        if (total_percent > 100.0F) {
            for (i = 0; i < KMI_LISTS; i++) {
                percent[i] = setup->fBufferSize[i] * 100.0F / total_percent;
            }
        } else {
            for (i = 0; i < KMI_LISTS; i++) {
                percent[i] = setup->fBufferSize[i];
            }
        }
        for (i = 0; i < KMI_LISTS; i++) {
            sizes[i] = (KMDWORD)(percent[i] * available / 100.0F) & ~7;
        }
        if (kmiDeviceExtension.capabilities & KMI_DUMMY_OPAQUE) {
            if (sizes[0] < DUMMY_OPAQUE_SHARE) {
                sizes[0] += DUMMY_OPAQUE_SHARE;
            }
        }
        total = 0;
        largest = -1;
        for (i = 0; i < KMI_LISTS; i++) {
            size = &sizes[i];
            total += *size;
            if (*(long *)size > largest) {
                largest_list = i;
                largest = sizes[i];
            }
        }
        if (total > available) {
            excess = total - available;
            sizes[largest_list] = sizes[largest_list] - excess;
            sizes[largest_list] &= ~31;
        }
        RESERVE_SPARE(KMI_LISTS);
        kmiSystemConfig.buffer = setup->pBufferDesc;
        STORE_LIST_SIZES();
        kmiSystemConfig.punch_through_words = sizes[4];
        translucent_modifier = &sizes[3];
        opaque_modifier = &sizes[1];
        opaque = &sizes[0];
        translucent = &sizes[2];
        punch_through = &sizes[4];
        kmiChkActiveListType(*opaque, *opaque_modifier, *translucent,
                             *translucent_modifier, *punch_through);
        setup->pBufferDesc->Reserved0 = kmiDeviceExtension.lists_used;
        for (i = 0; i < KMI_LISTS; i++) {
            kmiVertexStartOffset[i] = 0;
        }
        options = kmiGetPackOBPParam(sizes[0], sizes[1], sizes[2], sizes[3],
                                     sizes[4], 0);
        kmiGetNativeRegOBPSize(options);
        if (kmiDeviceExtension.latency_model == KM_LATENCYMODEL_2V) {
            banks = 1;
        }
        kmiGetVertexBasePointer(sizes[0], sizes[1], sizes[2], sizes[3],
                                sizes[4], 0, banks);
        SET_STARTS();
        kmiVertexBufferBase[4] = kmiVertexListBases[0].punch_through;
        INIT_CURSORS(KMI_LISTS, banks);
    } else {
        kmiDeviceExtension.frame_dma_wait = 1;
        START_TA();
        TA_LIST_MASKS(setup->pBufferDesc, direct_sizes);
        direct_sizes[4] =
            setup->pBufferDesc->Reserved0 & (1 << KM_PUNCHTHROUGH_POLYGON);
        kmiChkActiveListType(direct_sizes[0], direct_sizes[1], direct_sizes[2],
                             direct_sizes[3], direct_sizes[4]);
        options = kmiGetPackOBPParam(direct_sizes[0], direct_sizes[1],
                                     direct_sizes[2], direct_sizes[3],
                                     direct_sizes[4], 1);
        kmiGetNativeRegOBPSize(options);
    }
    kmiSystemConfig.texture_words = setup->nTextureMemorySize;
    if (kmiSystemConfig.texture_words & 7) {
        kmiSystemConfig.texture_words += 7;
        kmiSystemConfig.texture_words &= ~7;
    }
    kmiSystemConfig.ta_bytes = (kmiDeviceExtension.texture_memory_size -
                                (kmiSystemConfig.texture_words * WORD_BYTES) -
                                (kmiSystemConfig.frame_buffer_bytes * 2)) /
                               2;
    if (kmiGetProfileInt("HARDWARE", "EnableTexture16MB", 0) == 1) {
        if (kmiSystemConfig.ta_bytes > 2 * TA_BYTES_LIMIT) {
            kmiSystemConfig.ta_bytes = 2 * TA_BYTES_LIMIT;
        }
    } else {
        if (kmiSystemConfig.ta_bytes > TA_BYTES_LIMIT) {
            kmiSystemConfig.ta_bytes = TA_BYTES_LIMIT;
        }
    }
    available = kmiSystemConfig.ta_bytes;
    if (available < kmiSystemConfig.object_bytes) {
        return KMSTATUS_NOT_ENOUGH_MEMORY;
    }
    result = kmiTAallocEx(available, &buffers[0], &buffers[1]);
    if (result) {
        return result;
    }
    SET_TA_LAYOUT(options & ~strips);
    if (setup->flags & KM_CONFIGFLAG_USEDIRECTMODE) {
        kmiDeviceExtension.ta_busy = 1;
    }
    SET_DESCRIPTOR(setup->pBufferDesc);
    kmiSystemConfig.strip_buffer = strips;
    kmiDeviceExtension.strip_buffer = strips;
    kmiSystemConfig.frame[0].surface = setup->ppSurfaceDescArray[0];
    kmiSystemConfig.frame[0].width = setup->nWidth;
    kmiSystemConfig.frame[0].height = setup->nHeight;
    kmiSystemConfig.frame[0].clear = clear;
    kmiSystemConfig.frame[1].surface = setup->ppSurfaceDescArray[1];
    kmiSystemConfig.frame[1].width = setup->nWidth;
    kmiSystemConfig.frame[1].height = setup->nHeight;
    kmiSystemConfig.frame[1].clear = clear;
    kmiSystemConfig.front = setup->ppSurfaceDescArray[0];
    kmiSystemConfig.back = setup->ppSurfaceDescArray[1];
    kmiSystemConfig.vsync = sync;
    DEAD_TEST(clear);
    kmiSetSysConfigFlag(CONFIG_READY);
    result = kmiAllocSysConfig(kmiSystemConfig.mode);
    return result;
}

#define MARK_UNBUFFERED(list)                                                  \
    if (kmiDeviceExtension.vertex_buffer_model == NOBUF_MODEL(list))           \
    unbuffered[list] = 1
#define COUNT_LIST(words, list)                                                \
    if (words) {                                                               \
        kmiDeviceExtension.lists_used |= 1UL << (list);                        \
        count++;                                                               \
    }
KMDWORD kmiChkActiveListType(KMDWORD opaque, KMDWORD opaque_modifier,
                             KMDWORD translucent, KMDWORD translucent_modifier,
                             KMDWORD punch_through)
{
    KMDWORD unbuffered[KMI_LISTS];
    KMDWORD i;
    KMDWORD count = 0;
    for (i = 0; i < KMI_LISTS; i++) {
        unbuffered[i] = 0;
    }
    if (kmiDeviceExtension.latency_model == KM_LATENCYMODEL_2V) {
        MARK_UNBUFFERED(0);
        MARK_UNBUFFERED(1);
        MARK_UNBUFFERED(2);
        MARK_UNBUFFERED(3);
        MARK_UNBUFFERED(4);
    }
    opaque += unbuffered[0];
    opaque_modifier += unbuffered[1];
    translucent += unbuffered[2];
    translucent_modifier += unbuffered[3];
    punch_through += unbuffered[4];
    kmiDeviceExtension.lists_used = 0;
    COUNT_LIST(opaque, 0);
    COUNT_LIST(opaque_modifier, 1);
    COUNT_LIST(translucent, 2);
    COUNT_LIST(translucent_modifier, 3);
    COUNT_LIST(punch_through, 4);
    return count;
}

#define PACK_CODE(code, list)                                                  \
    (((code) << OPB_SHIFT(list)) & ((KMDWORD)OPB_CODE << OPB_SHIFT(list)))
KMDWORD kmiGetPackOBPParam(KMDWORD opaque, KMDWORD opaque_modifier,
                           KMDWORD translucent, KMDWORD translucent_modifier,
                           KMDWORD punch_through, KMDWORD direct)
{
    KMDWORD unread_words[4] = OPB_WORDS;
    KMDWORD packed = kmiDeviceExtension.ta_options & 0xff;
    KMDWORD opaque_code;
    KMDWORD opaque_modifier_code;
    KMDWORD translucent_code;
    KMDWORD translucent_modifier_code;
    KMDWORD punch_code;
    opaque_code = opaque_modifier_code = translucent_code =
        translucent_modifier_code = punch_code = OPB_NONE;
    if (opaque_modifier) {
        opaque_modifier_code = OPB_8;
    }
    if (translucent_modifier) {
        translucent_modifier_code = OPB_8;
    }
    if (punch_through) {
        punch_code = OPB_16;
    }
    if (direct == 1) {
        if (opaque) {
            opaque_code = OPB_16;
        }
        if (translucent) {
            translucent_code = OPB_16;
        }
    } else {
        if (opaque) {
            opaque_code = OPB_32;
        }
        if (translucent) {
            translucent_code = OPB_32;
        }
        if (opaque && translucent) {
            if (opaque < translucent) {
                opaque_code = OPB_16;
            } else {
                translucent_code = OPB_16;
            }
        }
    }
    if (kmiDeviceExtension.latency_model == KM_LATENCYMODEL_2V) {
        if (kmiDeviceExtension.vertex_buffer_model == NOBUF_MODEL(0)) {
            opaque_code = OPB_32;
        }
        if (kmiDeviceExtension.vertex_buffer_model == NOBUF_MODEL(1)) {
            opaque_modifier_code = OPB_16;
        }
        if (kmiDeviceExtension.vertex_buffer_model == NOBUF_MODEL(2)) {
            translucent_code = OPB_32;
        }
        if (kmiDeviceExtension.vertex_buffer_model == NOBUF_MODEL(3)) {
            translucent_modifier_code = OPB_16;
        }
        if (kmiDeviceExtension.vertex_buffer_model == NOBUF_MODEL(4)) {
            punch_code = OPB_32;
        }
    }
    packed |= PACK_CODE(opaque_code, 0) | PACK_CODE(opaque_modifier_code, 1) |
              PACK_CODE(translucent_code, 2) |
              PACK_CODE(translucent_modifier_code, 3) |
              PACK_CODE(punch_code, 4) | OPB_DOWNWARD;
    if (kmiDeviceExtension.capabilities & KMI_FLUSH_ENTRY) {
        kmiDeviceExtension.dummy_translucent =
            opaque_modifier_code && translucent_code && punch_code;
    }
    return packed;
}

#define FILL_HEADER(list, field)                                               \
    if (kmiDeviceExtension.latency_model == KM_LATENCYMODEL_3V ||              \
        kmiDeviceExtension.vertex_buffer_model != NOBUF_MODEL(list)) {         \
        for (i = 0; i < banks; i++)                                            \
            kmiMemCopy4(kmiVertexListBases[i].field, header, sizeof(header));          \
        kmiVertexStartOffset[list] = LIST_HEADER_WORDS;                                \
    }
#define FILL_NEXT(list, field)                                                 \
    if (kmiDeviceExtension.lists_used & (1 << (list))) {                       \
        header[0] = HEADER_CONTROL(list);                                      \
        FILL_HEADER(list, field);                                              \
    }
void kmiCopyDummyGlobalData(KMDWORD banks)
{
    KMDWORD header[LIST_HEADER_WORDS] = {HEADER_CONTROL(KM_OPAQUE_POLYGON),
                                         0,
                                         HEADER_TSP,
                                         0,
                                         0xffffffff,
                                         0xffffffff,
                                         0xffffffff,
                                         0xffffffff};
    KMDWORD i;
    struct kmi_list_bases *unused = kmiVertexListBases;
    if (kmiDeviceExtension.lists_used & (1 << KM_OPAQUE_POLYGON)) {
        FILL_HEADER(0, opaque);
    }
    FILL_NEXT(1, opaque_modifier);
    FILL_NEXT(2, translucent);
    FILL_NEXT(3, translucent_modifier);
    FILL_NEXT(4, punch_through);
}

#define CODE_AT(packed, list) (((packed) >> OPB_SHIFT(list)) & OPB_CODE)
void kmiGetNativeRegOBPSize(KMDWORD packed)
{
    KMDWORD opaque_code;
    KMDWORD opaque_modifier_code;
    KMDWORD translucent_code;
    KMDWORD translucent_modifier_code;
    KMDWORD punch_code;
    KMDWORD tiles;
    KMDWORD words[4] = OPB_WORDS;
    opaque_code = CODE_AT(packed, 0);
    opaque_modifier_code = CODE_AT(packed, 1);
    translucent_code = CODE_AT(packed, 2);
    translucent_modifier_code = CODE_AT(packed, 3);
    punch_code = CODE_AT(packed, 4);
    tiles = kmiDeviceExtension.tiles_x * kmiDeviceExtension.tiles_y;
    if (kmiDeviceExtension.capabilities & KMI_FLUSH_ENTRY) {
        if (kmiDeviceExtension.dummy_translucent) {
            tiles *= 4;
        } else {
            tiles *= 2;
        }
    }
    kmiSystemConfig.object_bytes =
        (((words[opaque_code] + words[opaque_modifier_code] +
           words[translucent_code] + words[translucent_modifier_code] +
           words[punch_code]) *
          WORD_BYTES) +
         REGION_ENTRY_BYTES) *
        tiles;
}

#define PLACE_LIST(list, field)                                                \
    if (kmiDeviceExtension.latency_model == KM_LATENCYMODEL_2V &&              \
        kmiDeviceExtension.vertex_buffer_model == NOBUF_MODEL(list)) {         \
        kmiVertexListBases[bank].field = (KMDWORD *)TA_INPUT;                          \
    } else if ((field) > 0) {                                                  \
        kmiVertexListBases[bank].field = (KMDWORD *)base[bank] + used;                 \
        used = used + (field);                                                 \
        used += LIST_SPARE_WORDS + 7;                                          \
        used &= ~7;                                                            \
    } else {                                                                   \
        kmiVertexListBases[bank].field = 0;                                            \
    }
KMSTATUS kmiGetVertexBasePointer(KMDWORD opaque, KMDWORD opaque_modifier,
                                 KMDWORD translucent,
                                 KMDWORD translucent_modifier,
                                 KMDWORD punch_through, KMDWORD spare,
                                 KMDWORD banks)
{
    long base[2];
    long used = 0;
    KMDWORD bank;
    kmiDeviceExtension.list_limit[0] = opaque * WORD_BYTES;
    kmiDeviceExtension.list_limit[1] = opaque_modifier * WORD_BYTES;
    kmiDeviceExtension.list_limit[2] = translucent * WORD_BYTES;
    kmiDeviceExtension.list_limit[3] = translucent_modifier * WORD_BYTES;
    kmiDeviceExtension.list_limit[4] = punch_through * WORD_BYTES;
    base[0] = (long)kmiDeviceExtension.vertex_base;
    for (bank = 0; bank < banks; bank++) {
        if (base[bank] & 31) {
            base[bank] = (base[bank] + 31) & ~31;
        }
        PLACE_LIST(0, opaque);
        PLACE_LIST(1, opaque_modifier);
        PLACE_LIST(2, translucent);
        PLACE_LIST(3, translucent_modifier);
        PLACE_LIST(4, punch_through);
        base[1] = base[0] + (used * WORD_BYTES);
        used = 0;
    }
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmiAllocSysConfig(KMINT32 mode)
{
    KMSTATUS result;
    KMDWORD i;
    KMDWORD surfaces = 2;
    KMDWORD bank;
    EMPTY_LOOP();
    if (mode == KMI_VERTEX_BUFFER) {
        result = kmCreateVertexBuffer(
            kmiSystemConfig.buffer, kmiSystemConfig.opaque_words,
            kmiSystemConfig.opaque_modifier_words,
            kmiSystemConfig.translucent_words,
            kmiSystemConfig.translucent_modifier_words);
        if (result) {
            return result;
        }
    }
    if (mode == KMI_TA_BUFFER) {
        result =
            kmCreateTABuffer(kmiSystemConfig.buffer, kmiSystemConfig.ta_bytes);
        if (result) {
            return result;
        }
    }
    if (kmiSystemConfig.frame[0].surface == kmiSystemConfig.frame[1].surface) {
        surfaces = 1;
    }
    for (i = 0; i < surfaces; i++) {
        result = kmCreateFrameBufferSurface(
            kmiSystemConfig.frame[i].surface, kmiSystemConfig.frame[i].width,
            kmiSystemConfig.frame[i].height, kmiSystemConfig.strip_buffer,
            kmiSystemConfig.frame[i].clear);
        if (result) {
            return result;
        }
    }
    result = kmActivateFrameBuffer(kmiSystemConfig.front, kmiSystemConfig.back,
                                   kmiSystemConfig.strip_buffer,
                                   kmiSystemConfig.vsync);
    if (result) {
        return result;
    }
    if (kmiDeviceExtension.latency_model == KM_LATENCYMODEL_2V ||
        g_kmi_ta_started == 1) {
        kmiDeviceExtension.ta_slot = kmiDeviceExtension.write_slot;
        kmiDeviceExtension.slot_state[kmiDeviceExtension.write_slot] =
            KMI_FRAME_WRITING;
        kmiDeviceExtension.flip_pending = 1;
        bank = kmiDeviceExtension.write_slot & 1;
        kmiWriteRegister(KMI_SOFT_RESET, RESET_TA);
        kmiWriteRegister(KMI_SOFT_RESET, 0);
        kmiWriteRegister(KMI_TA_OL_BASE,
                         kmiDeviceExtension.ta_bank[bank].ol_base);
        kmiWriteRegister(KMI_TA_OL_LIMIT,
                         kmiDeviceExtension.ta_bank[bank].ol_limit);
        kmiWriteRegister(KMI_TA_ISP_BASE,
                         kmiDeviceExtension.ta_bank[bank].isp_base);
        kmiWriteRegister(KMI_TA_ISP_LIMIT,
                         kmiDeviceExtension.ta_bank[bank].isp_limit);
        kmiWriteRegister(KMI_TA_NEXT_OPB_INIT,
                         kmiDeviceExtension.ta_bank[bank].next_opb_init);
        kmiWriteRegister(KMI_TA_LIST_INIT, LIST_INIT_START);
        kmiReadRegister(KMI_TA_LIST_INIT);
        kmiDeviceExtension.lists_done = 0;
        kmiDeviceExtension.lists_sent = kmiDeviceExtension.lists_used;
    }
    return result;
}
KMDWORD kmiAddSysConfigFlag(KMDWORD flags)
{
    g_kmi_sys_config_flags |= flags;
    return g_kmi_sys_config_flags;
}
KMDWORD kmiSetSysConfigFlag(KMDWORD flags)
{
    g_kmi_sys_config_flags = flags;
    return g_kmi_sys_config_flags;
}
KMDWORD kmiGetSysConfigFlag(void)
{
    return g_kmi_sys_config_flags;
}
void kmiDiscardRenderPipeline(void)
{
    KMI_RESET_SLOTS();
    WAIT_IDLE(render_busy);
    if (kmiDeviceExtension.latency_model == KM_LATENCYMODEL_3V) {
        WAIT_IDLE(ta_busy);
    }
    kmiDeviceExtension.ta_busy = 0;
    kmiDeviceExtension.render_busy = 0;
}
