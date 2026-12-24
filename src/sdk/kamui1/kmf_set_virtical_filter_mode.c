/* @unit 8c23c980-8c23cac0 @fill 00:00:0900 @poolalign 32 @shc 5.1r08 -speed */
typedef unsigned int U32;
typedef struct {
    int mode;
    U32 bpp_to_fb_width[7];
    U32 fb_lines;
    U32 display_width_to_offset_x[3];
    int offset_y;
    U32 origin_x;
    U32 vpos1;
    U32 vpos2;
    U32 polling_ta_to_stack_pointer[143];
    int dirty;
    U32 callback_pending_to_fb_clip_y[5];
    U32 read_size;
    U32 fb_write_stride;
    U32 read_control;
    U32 fb_write_control_to_y_coefficients[13];
    U32 scaler;
    U32 video;
} KmState;
extern volatile KmState kmiDeviceDisplayMode;
#define STATE kmiDeviceDisplayMode
#define KM_VGA 1
#define KMI_HEIGHT_480 0x20
#define KMI_FIELD_MODES 0x2c
#define KMI_FLICKER_FREE \
    ((STATE.mode & KM_VGA) == KM_VGA ? 0 : (STATE.mode & KMI_FIELD_MODES) == KMI_HEIGHT_480 ? 1 : 0)
extern void kmiWaitVlank(void);
extern void kmiWriteRegister(U32 reg, U32 val);

int kmfSetVirticalFilterMode(int mode)
{
    U32 v1 = STATE.vpos1;
    U32 v2 = STATE.vpos2;
    U32 h = STATE.fb_lines;
    U32 reg5c = STATE.read_size & 0xfff003ff;
    U32 regf4 = STATE.scaler;
    U32 low = regf4 & 0xffff;
    U32 regf0;

    switch (mode) {
    case 0:
        low = low & 0xff00;
        break;
    case 1:
    default:
        break;
    case 2:
        if ((STATE.mode & 3) == 0) {
            if ((STATE.mode & KMI_HEIGHT_480) != 0) {
                if (KMI_FLICKER_FREE) {
                } else {
                    low = 0x471;
                    h = 0xd6;
                    v1 = v1 + 12;
                    v2 = v2 + 12;
                }
            }
        }
        break;
    }

    regf4 = (regf4 & 0xffff0000) | low;
    regf0 = (v1 + STATE.offset_y) | ((v2 + STATE.offset_y) << 16);
    reg5c |= (h & 0x3ff) << 10;

    kmiWaitVlank();
    kmiWriteRegister(0x44, STATE.read_control & ~1U);
    kmiWriteRegister(0xe8, STATE.video | 8);
    kmiWriteRegister(0xf0, regf0);
    kmiWriteRegister(0x5c, reg5c);
    kmiWriteRegister(0xf4, regf4);
    STATE.dirty = 1;
    return 0;
}
