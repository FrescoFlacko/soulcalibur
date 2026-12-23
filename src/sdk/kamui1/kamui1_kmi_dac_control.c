/* @unit 8c23dd20-8c23e660 @fill 00:0900:0900 @poolalign 32 @shc 5.1r08 */
/* Kamui video signal timing: the register program and the PAL, NTSC and VGA set-ups. */
typedef unsigned long KMDWORD;
typedef long KMINT32;
/* the part of Kamui's device record this file uses */
struct kmi_device_extension {
    unsigned char version[4];
    KMDWORD chip;
    KMDWORD capabilities;
    unsigned char memory_alignment_to_texture_memory_size[0x14];
    KMDWORD blank_flags;
    KMINT32 display_mode;
    unsigned char bpp_to_display_height[0x28];
    KMINT32 offset_x;
    KMINT32 offset_y;
    KMINT32 origin_x;
    KMINT32 origin_y1;
    KMINT32 origin_y2;
    unsigned char polling_ta_to_fb_read_start2[0x274];
    KMDWORD sync_control;
    KMDWORD hblank_interrupt;
    KMDWORD vblank_interrupt;
    KMDWORD hblank;
    KMDWORD sync_load;
    KMDWORD vblank;
    KMDWORD sync_width;
    unsigned char y_coefficients_to_scaler_control[8];
    KMDWORD video_control;
    KMDWORD video_start_x;
    KMDWORD video_start_y;
    unsigned char reserved_308_and_feed_config[8];
    KMDWORD vblank_end;
    KMDWORD vblank_start;
    KMDWORD vblank_height;
};
struct scan_setup {
    int hblank_end;
    int hblank_start;
    int line_clocks;
    int vblank_end;
    int vblank_start;
    int lines;
    int hsync_width;
    int vsync_width;
    int broad_width;
    int equalize_width;
    int ntsc;
    int pal;
    int interlace;
    int hsync_polarity;
    int vsync_polarity;
    int blank_polarity;
    int blank_output;
    int field_source;
    int drive_sync;
    int composite_on_hsync;
    int master_hsync;
    int master_vsync;
    int master_blank;
    int master_csync;
    int second_field_only;
    int compare_lines;
    int sync_lock;
    int repeat_pixels;
    int pixel_delay;
    int vblank_start_interrupt;
    int vblank_end_interrupt;
};
struct display_setup {
    struct scan_setup scan;
    int frame[29];
    int origin_y1;
    int origin_y2;
    int origin_x;
};
extern volatile struct kmi_device_extension kmiDeviceExtension;
#define DEVICE kmiDeviceExtension
#define KMI_CAP_SYNC_STATUS 2
#define KM_VGA 1
#define KM_PIXEL_DOUBLE 0x10
#define KM_HEIGHT_480 0x20
#define KMI_FIELD_MODES 0x2c
#define KMI_TWO_FIELDS ((DEVICE.display_mode & KM_VGA) == KM_VGA ? 0 : (DEVICE.display_mode & KMI_FIELD_MODES) ? 1 : 0)
#define PACK_PAIR(low, high) (((low) & 0x7ff) | (((high) & 0x7ff) << 16))
extern KMDWORD kmiReadRegister(int reg);
extern int kmiVerifyWriteRegister(int reg, KMDWORD value);

void kmiDACControl(struct display_setup display)
{
    DEVICE.origin_x = display.origin_x;
    DEVICE.origin_y1 = display.origin_y1;
    DEVICE.origin_y2 = display.origin_y2;
    DEVICE.sync_control =
        display.scan.master_hsync | (display.scan.master_vsync << 1) |
        (display.scan.master_csync << 2) | (display.scan.sync_lock << 3) |
        (display.scan.interlace << 4) | (display.scan.second_field_only << 5) |
        (display.scan.ntsc << 6) | (display.scan.pal << 7) |
        (display.scan.drive_sync << 8) | (display.scan.composite_on_hsync << 9);
    DEVICE.hblank = PACK_PAIR(display.scan.hblank_start, display.scan.hblank_end);
    DEVICE.hblank_interrupt = (display.scan.hblank_start & 0x7ff) << 16;
    DEVICE.sync_load = PACK_PAIR(display.scan.line_clocks, display.scan.lines);
    DEVICE.vblank = PACK_PAIR(display.scan.vblank_start, display.scan.vblank_end);
    DEVICE.vblank_interrupt = PACK_PAIR(display.scan.vblank_start_interrupt,
                                        display.scan.vblank_end_interrupt);
    DEVICE.sync_width = (display.scan.hsync_width & 127) |
                        ((display.scan.vsync_width & 15) << 8) |
                        ((display.scan.broad_width & 0x3ff) << 12) |
                        ((display.scan.equalize_width & 127) << 22);
    DEVICE.video_control = (display.scan.hsync_polarity & 1) |
                           ((display.scan.vsync_polarity & 1) << 1) |
                           ((display.scan.blank_polarity & 1) << 2) |
                           ((display.scan.blank_output & 1) << 3) |
                           ((display.scan.field_source & 15) << 4) |
                           ((display.scan.repeat_pixels & 1) << 8) |
                           ((display.scan.pixel_delay & 63) << 16);
    DEVICE.video_start_x = DEVICE.origin_x + DEVICE.offset_x;
    DEVICE.video_start_y = (DEVICE.origin_y1 + DEVICE.offset_y) |
                           ((DEVICE.origin_y2 + DEVICE.offset_y) << 16);
    if (DEVICE.capabilities & KMI_CAP_SYNC_STATUS) {
        while (!(kmiReadRegister(0x10c) & 0x3ff)) {
        }
        while (kmiReadRegister(0x10c) & 0x3ff) {
        }
    }
    kmiVerifyWriteRegister(0xe8, DEVICE.video_control | 8);
    kmiVerifyWriteRegister(0x44, (DEVICE.blank_flags & 1) ? 0x800000 : 0);
    kmiVerifyWriteRegister(0x5c, 0);
    kmiVerifyWriteRegister(0xd0, DEVICE.sync_control);
    kmiVerifyWriteRegister(0xd8, DEVICE.sync_load);
    kmiVerifyWriteRegister(0xcc, DEVICE.vblank_interrupt);
    kmiVerifyWriteRegister(0xd4, DEVICE.hblank);
    kmiVerifyWriteRegister(0xdc, DEVICE.vblank);
    kmiVerifyWriteRegister(0xe0, DEVICE.sync_width);
    kmiVerifyWriteRegister(0xec, DEVICE.video_start_x);
    kmiVerifyWriteRegister(0xf0, DEVICE.video_start_y);
    kmiVerifyWriteRegister(0xc8, DEVICE.hblank_interrupt);
}

void kmiInitPAL(void)
{
    struct display_setup display;

    display.scan.line_clocks = 863;
    if (KMI_TWO_FIELDS) {
        display.scan.lines = 624;
    } else {
        display.scan.lines = 312;
    }
    display.scan.hblank_end = 141;
    display.scan.hblank_start = 843;
    display.scan.vblank_end = 44;
    display.scan.vblank_start = 620;
    display.scan.hsync_width = 63;
    display.scan.vsync_width = 5;
    display.scan.vblank_start_interrupt = 310;
    display.scan.vblank_end_interrupt = 21;
    if (KMI_TWO_FIELDS) {
        display.scan.broad_width = 362;
    } else {
        display.scan.broad_width = 799;
    }
    if (KMI_TWO_FIELDS) {
        display.scan.interlace = 1;
    } else {
        display.scan.interlace = 0;
    }
    display.scan.hsync_polarity = 0;
    display.scan.vsync_polarity = 0;
    display.scan.blank_polarity = 0;
    display.scan.blank_output = 0;
    if (KMI_TWO_FIELDS) {
        display.scan.field_source = 0;
    } else {
        display.scan.field_source = 2;
    }
    if (DEVICE.chip == 6) {
        display.scan.pixel_delay = 22;
    } else {
        display.scan.pixel_delay = 63;
    }
    if (DEVICE.display_mode & KM_PIXEL_DOUBLE) {
        display.scan.repeat_pixels = 0;
    } else {
        display.scan.repeat_pixels = 1;
    }
    display.scan.equalize_width = 31;
    display.scan.ntsc = 0;
    display.scan.pal = 1;
    display.scan.drive_sync = 1;
    display.scan.composite_on_hsync = 0;
    display.scan.master_hsync = 0;
    display.scan.master_vsync = 0;
    display.scan.master_blank = 0;
    display.scan.master_csync = 0;
    display.scan.sync_lock = 0;
    display.scan.second_field_only = 0;
    display.scan.compare_lines = 240;
    display.origin_x = 174;
    if (KMI_TWO_FIELDS) {
        display.origin_y1 = 45;
        display.origin_y2 = 46;
    } else {
        display.origin_y2 = display.origin_y1 = 46;
    }
    DEVICE.vblank_height = 240;
    DEVICE.vblank_end = display.scan.vblank_end / 2 + DEVICE.vblank_height;
    DEVICE.vblank_start = display.scan.vblank_end;
    kmiDACControl(display);
}

void kmiInitNTSC(void)
{
    struct display_setup display;
    int last;
    int middle;

    display.scan.line_clocks = 857;
    if (KMI_TWO_FIELDS) {
        display.scan.lines = 524;
    } else {
        display.scan.lines = 262;
    }
    display.scan.hblank_end = 126;
    display.scan.hblank_start = 837;
    middle = 258;
    if (KMI_TWO_FIELDS) {
        display.scan.vblank_end = 36;
        display.scan.vblank_start = 516;
    } else {
        display.scan.vblank_end = 18;
        display.scan.vblank_start = middle;
    }
    display.scan.hsync_width = 63;
    last = 21;
    if (DEVICE.display_mode & KM_HEIGHT_480) {
        display.scan.vblank_start_interrupt = 260;
    } else {
        display.scan.vblank_start_interrupt = middle;
    }
    display.scan.vblank_end_interrupt = last;
    if (KMI_TWO_FIELDS) {
        display.scan.vsync_width = 6;
    } else {
        display.scan.vsync_width = 3;
    }
    if (KMI_TWO_FIELDS) {
        display.scan.broad_width = 364;
    } else {
        display.scan.broad_width = 793;
    }
    if (KMI_TWO_FIELDS) {
        display.scan.equalize_width = 31;
    } else {
        display.scan.equalize_width = 15;
    }
    display.scan.ntsc = 1;
    display.scan.pal = 0;
    if (KMI_TWO_FIELDS) {
        display.scan.interlace = 1;
    } else {
        display.scan.interlace = 0;
    }
    display.scan.hsync_polarity = 0;
    display.scan.vsync_polarity = 0;
    display.scan.blank_polarity = 0;
    display.scan.blank_output = 0;
    display.scan.field_source = 0;
    if (DEVICE.chip == 6) {
        display.scan.pixel_delay = 22;
    } else {
        display.scan.pixel_delay = 31;
    }
    if (DEVICE.display_mode & KM_PIXEL_DOUBLE) {
        display.scan.repeat_pixels = 0;
    } else {
        display.scan.repeat_pixels = 1;
    }
    display.scan.drive_sync = 1;
    display.scan.composite_on_hsync = 0;
    display.scan.master_hsync = 0;
    display.scan.master_vsync = 0;
    display.scan.master_blank = 0;
    display.scan.master_csync = 0;
    display.scan.sync_lock = 0;
    display.origin_x = 164;
    display.scan.compare_lines = 480;
    display.scan.second_field_only = 0;
    if (KMI_TWO_FIELDS) {
        display.origin_y2 = display.origin_y1 = 18;
    } else {
        display.origin_y1 = 17;
        display.origin_y2 = 18;
    }
    DEVICE.vblank_height = 240;
    DEVICE.vblank_end = display.scan.vblank_end / 2 + DEVICE.vblank_height;
    DEVICE.vblank_start = display.scan.vblank_end;
    kmiDACControl(display);
}

void kmiInitVGA(void)
{
    struct display_setup display;

    display.scan.line_clocks = 857;
    display.scan.lines = 524;
    display.scan.hblank_end = 126;
    display.scan.hblank_start = 837;
    display.scan.vblank_end = 40;
    display.scan.vblank_start = 520;
    display.scan.hsync_width = 63;
    display.scan.vsync_width = 3;
    display.scan.broad_width = 793;
    display.scan.equalize_width = 15;
    display.scan.vblank_start_interrupt = 520;
    display.scan.vblank_end_interrupt = 21;
    display.scan.hsync_polarity = 0;
    display.scan.vsync_polarity = 0;
    display.scan.blank_polarity = 0;
    display.scan.blank_output = 0;
    display.scan.field_source = 0;
    if (DEVICE.chip == 6) {
        display.scan.pixel_delay = 22;
    } else {
        display.scan.pixel_delay = 31;
    }
    display.scan.repeat_pixels = 0;
    display.scan.ntsc = 0;
    display.scan.pal = 0;
    display.scan.interlace = 0;
    display.scan.drive_sync = 1;
    display.scan.composite_on_hsync = 0;
    display.scan.master_hsync = 0;
    display.scan.master_vsync = 0;
    display.scan.master_blank = 0;
    display.scan.master_csync = 0;
    display.scan.sync_lock = 0;
    display.scan.second_field_only = 0;
    display.scan.compare_lines = 480;
    display.origin_x = 144;
    display.origin_y1 = 35;
    display.origin_y2 = 35;
    display.origin_x = 168;
    display.origin_y1 = 40;
    display.origin_y2 = 40;
    DEVICE.vblank_height = 480;
    DEVICE.vblank_end = display.scan.vblank_end + DEVICE.vblank_height;
    DEVICE.vblank_start = display.scan.vblank_end;
    kmiDACControl(display);
}
