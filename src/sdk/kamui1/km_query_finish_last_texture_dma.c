/* @unit 8c224300-8c224360 @fill 00:00:0900 @poolalign 32 @shc 5.1r08 -speed */
/* Kamui: has the frame's last texture DMA finished (kmglobal.c).
   The structure follows the Sonic Adventure decompilation, checked against this ROM. */
#define TRUE (1)
typedef unsigned int KMSTATUS;
typedef int KMINT32;
typedef int KMBOOLEAN;
typedef unsigned long KMDWORD;
typedef KMDWORD *PKMDWORD;
#define KMSTATUS_SUCCESS 0
#define KMSTATUS_NOT_FINISH_DMA 17
typedef void (*PKMCALLBACKFUNC)(void *pArgs);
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
extern volatile struct kmi_device_extension kmiDeviceExtension;
KMSTATUS kmQueryFinishLastTextureDMA(void);
extern KMBOOLEAN kmiQueryFinishDMA(KMDWORD handle);

KMSTATUS kmQueryFinishLastTextureDMA(void)
{
    if (kmiDeviceExtension.frame_dma_wait == TRUE) {
        return KMSTATUS_SUCCESS;
    }
    if (kmiQueryFinishDMA(kmiDeviceExtension.frame_dma) == TRUE) {
        return KMSTATUS_SUCCESS;
    }
    return KMSTATUS_NOT_FINISH_DMA;
}
