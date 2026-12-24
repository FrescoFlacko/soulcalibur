/* @unit 8c23aba0-8c23b020 @fill 00:00:0900 @poolalign 32 @shc 5.1r08 -noloop -speed */
/* Kamui driver state, and the hardware's setup and release. The structure follows
   the Sonic Adventure decompilation's internal_kamui_lib.c, checked against this ROM. */
typedef unsigned int KMSTATUS;
typedef int KMINT32;
typedef int KMBOOLEAN;
typedef unsigned long KMDWORD;
typedef KMDWORD *PKMDWORD;
typedef float KMFLOAT;
typedef void (*PKMCALLBACKFUNC)(void *argument);
struct kmi_version_info {
    KMDWORD major, minor, revision, build;
    char *copyright;
};
struct kmi_callback {
    PKMCALLBACKFUNC function;
    void *argument;
};
struct kmi_ta_layout {
    KMDWORD region_array;
    KMDWORD object_list;
    KMDWORD isp_params;
    KMDWORD tsp_params;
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
    KMDWORD strip_buffer;
    KMDWORD level_adjust;
    KMDWORD skip_lines;
    KMDWORD fb_width;
    KMDWORD fb_lines;
    KMDWORD display_width;
    KMDWORD display_height;
    KMDWORD offset_x;
    KMDWORD offset_y;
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
    KMDWORD regions_stale;
    KMDWORD presort;
    KMDWORD global_clip;
    KMDWORD global_clip_width;
    KMDWORD global_clip_height;
    KMDWORD another_modifier;
    KMDWORD another_modifier_list;
    KMDWORD strip_length;
    KMINT32 vsync_remaining;
    KMINT32 vsync_wait;
    KMBOOLEAN wait_vsync;
    KMDWORD reserved_1ec;
    unsigned char reserved_1f0[0x18];
    KMDWORD render_busy;
    KMDWORD ta_busy;
    unsigned char reserved_210[8];
    KMDWORD field_offset[2];
    unsigned char reserved_220[4];
    KMDWORD render_timeout;
    KMDWORD vertex_timeout;
    KMDWORD vsync_timeout;
    struct kmi_callback callback[9];
    unsigned char reserved_278[4];
    KMDWORD stack_pointer;
    unsigned char reserved_280[0x20];
    KMDWORD display_changed;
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
    KMDWORD slot_state[4];
    KMDWORD write_slot;
    KMDWORD render_slot;
    KMDWORD ta_slot;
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
    KMDWORD frame_dma;
    KMDWORD frame_dma_wait;
    KMDWORD common_modifier;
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
extern volatile struct kmi_device_extension *volatile kmiHardwareResource;
extern struct kmi_version_info kmiVersionInfo;
extern char k_kamui_copyright_text[];
extern const char k_kmi_profile_section_render[];
extern const char k_kmi_profile_key_vsync_count[];
extern const char k_kmi_profile_key_region_size[];
extern const char k_kmi_profile_key_isp_param_size[];
extern const char k_kmi_profile_key_tsp_param_size[];
extern const char k_kmi_profile_key_obj_list_size[];
extern const char k_kmi_profile_section_vertex_buffer[];
extern const char k_kmi_profile_key_buffer_base[];
extern const char k_kmi_profile_key_buffer_size[];
extern const char k_kmi_profile_key_pooling_ta_status[];
extern const char k_kmi_profile_key_render_timeout[];
extern const char k_kmi_profile_key_vertex_timeout[];
extern const char k_kmi_profile_key_vsync_timeout[];
extern void *memset(void *at, int value, unsigned int size);
extern KMINT32 kmiGetProfileInt(const char *section, const char *key, KMDWORD fallback);
extern void kmiInitCallback(void);
extern void kmiInitRenderer(void);
extern void kmiUnloadDevice(void);
extern int kmiInitializeBackGroundPlane(void);
extern void kmiModuleInitialize(void);
extern void kmiInitializeDevice(void);
extern void kmiInitializeTA(void);
extern KMSTATUS kmiFBinit(void);
extern void kmiInitInterrupt(void);
extern void kmiInitializeFog(void);
extern void kmiSetTAEnvironment(KMDWORD region_array, KMDWORD object_list, KMDWORD isp_params,
                                KMDWORD tsp_params, KMDWORD options, KMDWORD mode);
extern KMINT32 kmiWriteRegister(KMDWORD reg, KMDWORD value);

KMSTATUS kmiInitTimer(void)
{
    return 0;
}

void kmiInitializeDriver(void)
{
    KMDWORD region_size;
    KMDWORD object_size;
    KMDWORD isp_size;
    KMDWORD tsp_size;
    KMDWORD isp_offset;
    KMDWORD tsp_offset;
    KMDWORD object_offset;
    KMDWORD i;
    KMDWORD limit;
    if (!kmiHardwareResource) {
        kmiHardwareResource = &kmiDeviceExtension;
        memset((void *)kmiHardwareResource, 0, sizeof(kmiDeviceExtension));
    } else {
    }
    kmiVersionInfo.major = 3;
    kmiVersionInfo.minor = 2;
    kmiVersionInfo.revision = 6;
    kmiVersionInfo.build = 2;
    kmiVersionInfo.copyright = k_kamui_copyright_text;
    kmiDeviceExtension.version = &kmiVersionInfo;
    kmiDeviceExtension.strip_buffer = 0;
    kmiDeviceExtension.level_adjust = 0;
    kmiDeviceExtension.skip_lines = 0;
    kmiDeviceExtension.offset_x = 0;
    kmiDeviceExtension.offset_y = 0;
    kmiInitCallback();
    kmiDeviceExtension.render_busy = 0;
    kmiDeviceExtension.ta_busy = 0;
    kmiDeviceExtension.vsync_wait =
        kmiGetProfileInt(k_kmi_profile_section_render, k_kmi_profile_key_vsync_count, 1) - 1;
    kmiDeviceExtension.vsync_remaining = kmiDeviceExtension.vsync_wait;
    kmiDeviceExtension.memory_alignment = 0x10000;
    kmiDeviceExtension.texture_memory_size = 0x800000;
    kmiDeviceExtension.texture_memory_size2 = 0x800000;
    kmiDeviceExtension.global_clip = 0;
    kmiDeviceExtension.presort = 0;
    kmiDeviceExtension.regions_stale = 0;
    kmiDeviceExtension.strip_length = 3;
    kmiDeviceExtension.display_changed = 1;
    kmiInitializeBackGroundPlane();
    region_size =
        kmiGetProfileInt(k_kmi_profile_section_render, k_kmi_profile_key_region_size, 0x6000);
    object_size =
        kmiGetProfileInt(k_kmi_profile_section_render, k_kmi_profile_key_obj_list_size, 0x7a000);
    isp_size =
        kmiGetProfileInt(k_kmi_profile_section_render, k_kmi_profile_key_isp_param_size, 0x180000);
    tsp_size =
        kmiGetProfileInt(k_kmi_profile_section_render, k_kmi_profile_key_tsp_param_size, 0x180000);
    region_size = (region_size >> 11) << 11;
    object_size = (object_size >> 11) << 11;
    isp_size = (isp_size >> 11) << 11;
    tsp_size = (tsp_size >> 11) << 11;
    kmiDeviceExtension.isp_size = isp_size;
    kmiDeviceExtension.tsp_size = tsp_size;
    isp_offset = region_size + object_size;
    tsp_offset = isp_offset + isp_size;
    object_offset = region_size;

    for (i = 0; i < 2; i++) {
        kmiDeviceExtension.ta_layout[i].region_array = i * 0x400000;
        kmiDeviceExtension.ta_layout[i].object_list = object_offset + (i * 0x400000);
        kmiDeviceExtension.ta_layout[i].isp_params = isp_offset + (i * 0x400000);
        kmiDeviceExtension.ta_layout[i].tsp_params = tsp_offset + (i * 0x400000);
        kmiDeviceExtension.bank_limit[i] = 0x7d0000 - (i * 0x400000);
    }
    kmiDeviceExtension.latency_model = 0;
    kmiDeviceExtension.vertex_buffer_model = 0;
    kmiDeviceExtension.slot_state[0] = 0;
    kmiDeviceExtension.slot_state[1] = (-1);
    kmiDeviceExtension.slot_state[2] = (-1);
    kmiDeviceExtension.slot_state[3] = (-1);
    kmiDeviceExtension.write_slot = 0;
    kmiDeviceExtension.render_slot = 0;
    kmiDeviceExtension.ta_slot = 0;
    kmiDeviceExtension.frame_dma = 0;
    kmiDeviceExtension.common_modifier = 0;
    kmiDeviceExtension.frame_dma_wait = 1;
    kmiDeviceExtension.vertex_base = kmiGetProfileInt(k_kmi_profile_section_vertex_buffer,
                                                      k_kmi_profile_key_buffer_base, 0xacc00000);
    kmiDeviceExtension.vertex_size = kmiGetProfileInt(k_kmi_profile_section_vertex_buffer,
                                                      k_kmi_profile_key_buffer_size, 0x400000);
    kmiDeviceExtension.polling_ta =
        kmiGetProfileInt(k_kmi_profile_section_render, k_kmi_profile_key_pooling_ta_status, 0);
    kmiDeviceExtension.render_timeout =
        kmiGetProfileInt(k_kmi_profile_section_render, k_kmi_profile_key_render_timeout, 10);
    kmiDeviceExtension.vertex_timeout =
        kmiGetProfileInt(k_kmi_profile_section_render, k_kmi_profile_key_vertex_timeout, 10);
    kmiDeviceExtension.vsync_timeout =
        kmiGetProfileInt(k_kmi_profile_section_render, k_kmi_profile_key_vsync_timeout, 10);
    kmiDeviceExtension.another_modifier = 0;
    kmiDeviceExtension.another_modifier_list = 1;
    kmiDeviceExtension.ta_options = 15;
    kmiDeviceExtension.ta_options |= 0;
    kmiDeviceExtension.field_offset[0] = 0;
    kmiDeviceExtension.field_offset[1] = 0;
    kmiInitTimer();
    do { /* SHC regalloc barrier */
        kmiInitRenderer();
    } while (0);
}

void kmiReleaseHardware(void)
{
    if (kmiHardwareResource) {
        kmiUnloadDevice();
        kmiHardwareResource = 0;
    }
}

void kmiInitializeHardware(void)
{
    kmiModuleInitialize();
    kmiInitializeDevice();
    kmiInitializeTA();
    kmiFBinit();
    kmiInitInterrupt();
    kmiInitializeFog();
    kmiDeviceExtension.ta_buffer_size = 0x100000;
    kmiDeviceExtension.tiles_x = 0;
    kmiDeviceExtension.tiles_y = 0;
    kmiDeviceExtension.dummy_translucent = 0;
    kmiSetTAEnvironment(kmiDeviceExtension.ta_layout[0].region_array >> 7,
                        kmiDeviceExtension.ta_layout[0].object_list >> 7,
                        kmiDeviceExtension.ta_layout[0].isp_params >> 7,
                        kmiDeviceExtension.ta_layout[0].tsp_params >> 7,
                        kmiDeviceExtension.ta_options, 0);
}

KMINT32 kmiVerifyWriteRegister(KMDWORD reg, KMDWORD data)
{
    return kmiWriteRegister(reg, data);
}

void kmiWaitAccurate(KMFLOAT seconds)
{
    volatile KMDWORD count;
    for (count = 0; count < (KMDWORD)(KMINT32)(seconds * 2000.0F); count++) {
    }
}

void kmiFatalErrorEntry(KMDWORD code)
{
    kmiDeviceExtension.callback[8].function((void *)code);
}
