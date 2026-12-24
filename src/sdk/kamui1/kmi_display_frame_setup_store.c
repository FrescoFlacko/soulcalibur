/* @unit 8c23d6a0-8c23dd20 @fill 00:0900:0900 @poolalign 32 @shc 5.1r08 -speed */
/* Kamui frame buffer control: register values from a frame description, and the description itself. */
typedef unsigned int U32;
typedef struct {
    int read_width;
    int read_lines;
    int modulus;
    int half_width;
    int vertical_scale;
    int filter_a;
    int filter_b;
    int scaler_field;
    int read_enable;
    int interlace;
    int repeat_lines;
    int dither;
    int write_format;
    int pad_value;
    int alpha_cutoff;
    int read_format;
    int concat;
    int write_stride;
    int video_burst;
    int video_latency;
    int write_burst;
    int max_x;
    int min_x;
    int max_y;
    int min_y;
    int strip_buffer;
    int strip_lines;
    int full_clock;
    int key_threshold;
} FrameSetup;
/* the part of the driver state this file uses */
typedef struct {
    int mode;
    U32 bpp_to_strip_buffer[4];
    int level_adjust;
    int skip_lines;
    U32 fb_width;
    U32 fb_lines;
    int width;
    int height;
    U32 offset_x[1];
    int offset_y;
    U32 origin_x_to_polling_ta[4];
    U32 flags;
    U32 ta_layout_to_ta_busy[107];
    int field_offset[2];
    U32 render_timeout_to_callback_pending[35];
    U32 clip_x;
    U32 clip_y;
    U32 burst;
    U32 read_size;
    U32 write_stride;
    U32 read_control;
    U32 write_control;
    U32 fb_read_start1_to_sync_width[11];
    U32 y_coefficients;
    U32 scaler;
    U32 video_control_to_ta_buffer_size[86];
    U32 tiles_x;
    U32 tiles_y;
} KmState;
typedef struct {
    int bits[6];
} FormatBits;
extern const FormatBits k_kmi_fb_format_bits; /* bits per pixel by frame buffer format */
extern volatile KmState kmiDeviceDisplayMode;
#define STATE kmiDeviceDisplayMode
#define KM_VGA 1
#define KMI_HEIGHT_480 0x20
#define KMI_FIELD_MODES 0x2c
#define KMI_FLICKER_FREE \
    ((STATE.mode & KM_VGA) == KM_VGA ? 0 : (STATE.mode & KMI_FIELD_MODES) == KMI_HEIGHT_480 ? 1 : 0)
#define SCALE_ONE 0x400
#define SCALE_FIELD 0x401
#define SCALE_DOUBLE 0x800
#define TILE_SIZE 32
#define TILE_ROWS 15
#define PACK_PAIR(low, high) (((low)&0x7ff) | (((high)&0x7ff) << 16))

void kmi_display_frame_setup_store(FrameSetup frame)
{
    STATE.clip_x = PACK_PAIR(frame.min_x, frame.max_x);
    STATE.clip_y = PACK_PAIR(frame.min_y, frame.max_y);
    STATE.burst = (frame.video_burst & 15) | ((frame.video_latency & 31) << 4) |
                  ((frame.write_burst & 15) << 9);
    STATE.fb_width = frame.read_width;
    STATE.fb_lines = frame.read_lines;
    if (STATE.offset_y > 0) {
        STATE.read_size = (frame.read_width & 0x3ff) |
                          (((frame.read_lines - STATE.offset_y) & 0x3ff) << 10) |
                          ((frame.modulus & 0x3ff) << 20);
    } else {
        STATE.read_size = (frame.read_width & 0x3ff) | ((frame.read_lines & 0x3ff) << 10) |
                          ((frame.modulus & 0x3ff) << 20);
    }
    STATE.y_coefficients = (unsigned char)frame.filter_a | ((unsigned char)frame.filter_b << 8);
    STATE.scaler = (unsigned short)frame.vertical_scale | ((frame.half_width & 1) << 16) |
                   ((frame.scaler_field & 1) << 18);
    STATE.write_stride = frame.write_stride & 0x1ff;
    STATE.write_control = (frame.write_format & 7) | ((frame.dither & 1) << 3) |
                          ((unsigned char)frame.pad_value << 8) |
                          ((unsigned char)frame.alpha_cutoff << 16);
    STATE.read_control = (frame.read_enable & 1) | ((frame.repeat_lines & 1) << 1) |
                         ((frame.read_format & 3) << 2) | ((frame.concat & 7) << 4) |
                         ((unsigned char)frame.key_threshold << 8) |
                         ((frame.strip_lines & 31) << 16) | ((frame.strip_buffer & 1) << 22) |
                         ((frame.full_clock & 1) << 23);
}

int kmiFBControl(int width, int height, int format, int two_fields, int dither, int anti_alias)
{
    FrameSetup frame;
    int pixel_bits[6];
    int extra_rows;
    int fields;
    int bits;
    int horizontal_factor;
    int pitch;
    int last;

    *(FormatBits *)pixel_bits = k_kmi_fb_format_bits;
    bits = pixel_bits[format];
    if (anti_alias && height == 240) {
        height <<= 1;
    }
    STATE.width = width;
    STATE.height = height;
    frame.read_enable = 1;
    frame.alpha_cutoff = 0;
    frame.pad_value = 0;
    frame.concat = 0;
    frame.key_threshold = 0;
    frame.strip_lines = 0;
    frame.strip_buffer = 0;
    if (STATE.mode & KM_VGA) {
        frame.full_clock = 1;
        fields = 1;
        extra_rows = 0;
    } else {
        frame.full_clock = 0;
        if (two_fields == 1) {
            fields = 2;
            extra_rows = 0;
        } else {
            fields = 1;
            extra_rows = 1;
        }
    }
    switch (bits) {
    case 16:
        if (format == 3) {
            frame.write_format = 3;
            frame.read_format = 0;
        } else if (format == 0) {
            frame.write_format = 1;
            frame.read_format = 1;
        } else if (format == 1) {
            frame.write_format = 0;
            frame.read_format = 0;
        } else {
            frame.write_format = 1;
            frame.read_format = 1;
        }
        frame.dither = dither;
        break;
    case 24:
        frame.write_format = 4;
        frame.read_format = 2;
        frame.dither = 0;
        break;
    case 32:
        frame.write_format = 6;
        frame.read_format = 3;
        frame.dither = 0;
        break;
    }
    frame.repeat_lines = 0;
    frame.interlace = two_fields;
    frame.scaler_field = 0;
    frame.write_stride = width * bits / 64;
    frame.read_width = width * bits / 32 - 1;
    pitch = bits / 8 * width;
    last = height - 1;
    if (two_fields == 1) {
        if (height == 480) {
            frame.read_lines = 239;
            frame.modulus = width * bits / 32 + 1;
            if (STATE.mode & 2) {
                STATE.field_offset[0] = 0;
                STATE.field_offset[1] = pitch;
            } else {
                STATE.field_offset[0] = 0;
                STATE.field_offset[1] = pitch;
            }
        } else {
            frame.read_lines = last;
            STATE.field_offset[0] = 0;
            STATE.field_offset[1] = pitch;
            frame.modulus = 1;
        }
    } else if (STATE.mode & KM_VGA) {
        frame.read_lines = last;
        STATE.field_offset[0] = 0;
        STATE.field_offset[1] = pitch;
        frame.modulus = 1;
    } else if (height == 480) {
        frame.read_lines = 239;
        STATE.field_offset[0] = 0;
        STATE.field_offset[1] = pitch;
        frame.modulus = width * bits / 32 + 1;
    } else {
        frame.read_lines = last;
        STATE.field_offset[0] = 0;
        STATE.field_offset[1] = pitch;
        frame.modulus = 1;
    }
    if (anti_alias) {
        STATE.flags |= 1;
        horizontal_factor = 2;
        frame.half_width = 1;
        if (STATE.mode & KM_VGA) {
            frame.vertical_scale = SCALE_FIELD;
            frame.read_lines = frame.read_lines - 2;
        } else {
            switch (STATE.mode & ~0x13) {
            case 36:
            case 40:
                frame.vertical_scale = SCALE_FIELD;
                frame.modulus = width * bits / 32 + 1;
                frame.read_lines = frame.read_lines - 2;
                break;
            case 32:
            case 0:
            case 4:
                STATE.field_offset[0] = 0;
                STATE.field_offset[1] = 0;
                frame.vertical_scale = SCALE_DOUBLE;
                frame.modulus = 1;
                frame.read_lines = frame.read_lines - 2;
                break;
            }
        }
    } else {
        frame.half_width = 0;
        if (KMI_FLICKER_FREE) {
            frame.vertical_scale = SCALE_DOUBLE;
            frame.read_lines = 238;
            STATE.field_offset[0] = 0;
            STATE.field_offset[1] = 0;
            frame.modulus = 1;
        } else if (STATE.mode & KM_VGA) {
            frame.vertical_scale = SCALE_ONE;
        } else if (STATE.mode & KMI_HEIGHT_480) {
            frame.vertical_scale = SCALE_FIELD;
            frame.read_lines = frame.read_lines - 2;
        } else {
            frame.vertical_scale = SCALE_ONE;
            frame.read_lines = frame.read_lines - 1;
        }
        horizontal_factor = 1;
    }
    frame.filter_a = 64;
    frame.filter_b = 128;
    STATE.tiles_x = width / TILE_SIZE * horizontal_factor;
    STATE.tiles_y = fields * height / TILE_SIZE + extra_rows;
    if (STATE.tiles_y > TILE_ROWS) {
        STATE.tiles_y = TILE_ROWS;
    }
    frame.video_latency = 9;
    frame.video_burst = 6;
    if (bits == 16) {
        frame.write_burst = 8;
    } else {
        frame.write_burst = 11;
    }
    frame.min_x = 0;
    frame.max_x = width - 1;
    frame.min_y = 0;
    if (KMI_FLICKER_FREE) {
        frame.max_y = height / 2 - 1;
    } else {
        frame.max_y = last;
    }
    kmi_display_frame_setup_store(frame);
    STATE.skip_lines = 0;
    STATE.level_adjust = 0;
    return 0;
}

void noop_stub_after_kmiFBControl(void)
{
}
