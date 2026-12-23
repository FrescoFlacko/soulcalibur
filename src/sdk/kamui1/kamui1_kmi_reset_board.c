/* @unit 8c23a780-8c23ab40 @fill 00:00:0900 @poolalign 32 @shc 5.1r08 -noloop -speed */
typedef unsigned int U32;
extern volatile U32 kmiISPFeedConfig;
extern volatile U32 kmiDeviceCore;
extern volatile U32 kmiDeviceCapabilities;
extern volatile U32 kmiDeviceVideoMode;
extern int kmiWriteRegister(U32 reg, U32 value);
extern U32 kmiReadRegister(U32 reg);
extern int kmiVerifyWriteRegister(U32 reg, U32 value);
extern void kmiMemCopy4(U32 dst, const void *src, U32 size);

void kmiResetBoard(void)
{
    kmiWriteRegister(8, 3);
    kmiWriteRegister(0, 0);
    kmiWriteRegister(8, 0);
}

void kmiCheckRenderer(void)
{
}

int kmiInitializeDevice(void)
{
    U32 id;
    U32 revision;
    int format;
    U32 value;
    U32 timing;
    U32 zero;
    int i;

    timing = 0x0dd18957;
    kmiISPFeedConfig = 0;
    id = kmiReadRegister(0);
    revision = kmiReadRegister(4);
    kmiDeviceCore = 5;
    if (id != 0x17fd11db) {
        kmiDeviceCore = 5;
    } else if (revision == 1) {
        kmiDeviceCore = 5;
    } else if (revision >= 17) {
        kmiDeviceCore = 6;
        kmiISPFeedConfig = 0x00800408;
        timing = 0x15d1c951;
    }
    format = *(U32 *)0xa05f689c;
    switch (format) {
    case 0:
        kmiDeviceCapabilities = 0;
        value = 0;
        break;
    case 1:
        kmiDeviceCapabilities = 1;
        value = 0;
        break;
    case 2:
        kmiDeviceCapabilities = 3;
        value = 0x101;
        break;
    case 4:
    case 5:
    case 6:
        kmiDeviceCapabilities = 127;
        value = 0x00010101;
        break;
    case 8:
        kmiDeviceCapabilities = 31;
        value = 0x101;
        break;
    case 9:
        kmiDeviceCapabilities = 15, value = 0x101;
        break;
    default:
        kmiDeviceCapabilities = 15;
        value = 0x101;
        break;
    }
    kmiWriteRegister(0xa8, timing);
    kmiWriteRegister(0xa0, 32);
    kmiWriteRegister(8, 0);
    kmiWriteRegister(0xe4, 3);
    kmiWriteRegister(72, 9);
    if (kmiDeviceVideoMode & 1) {
        kmiVerifyWriteRegister(68, 0x00800000);
    } else {
        kmiVerifyWriteRegister(68, 0);
    }
    kmiWriteRegister(92, 0);
    kmiWriteRegister(104, 0x02800000);
    kmiWriteRegister(108, 0x01e00000);
    if (kmiDeviceCore == 6) {
        kmiWriteRegister(0x110, 0x00093f39);
        kmiWriteRegister(0x98, kmiISPFeedConfig);
    } else {
        kmiWriteRegister(0x110, 0x00092039);
    }
    kmiWriteRegister(76, 160);
    kmiWriteRegister(116, 0);
    kmiWriteRegister(120, 0x3f800000);
    kmiWriteRegister(132, 0);
    kmiWriteRegister(48, value);
    kmiWriteRegister(176, 0x007f7f7f);
    kmiWriteRegister(180, 0x007f7f7f);
    kmiWriteRegister(192, 0);
    kmiWriteRegister(188, 0xffffffff);
    kmiWriteRegister(128, 7);
    kmiWriteRegister(136, 0x3727c5a0);
    kmiWriteRegister(140, 0x01203000);
    kmiWriteRegister(116, 1);
    if (kmiDeviceCore != 6) {
        while (1) {
        }
    }
    kmiWriteRegister(124, kmiDeviceCore == 6 ? 0x0027df77 : 0x0007df77);
    zero = 0;
    for (i = 0; i < 0x200000; i++) {
        kmiMemCopy4(0xa5000000 + i * 4, &zero, 4);
    }
    return 1;
}

void kmiInitializeFog(void)
{
    register int v1;
    register int v2;
    int reg;
    kmiWriteRegister(0xb8, 0x0000ff07);
    kmiWriteRegister(0xb4, 0x007f7f7f);
    kmiWriteRegister(0xb0, 0x007f7f7f);
    reg = 0x200;
    v2 = 254;
    for (v1 = 255; v1 > 127; v1--, reg += 4, v2--) {
        kmiWriteRegister(reg, (unsigned short)(((unsigned char)v1 << 8) | (unsigned char)v2));
    }
}

void kmiUnloadDevice(void)
{
}
