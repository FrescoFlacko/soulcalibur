/* @unit 8c21ed54-8c21eeb4 @fill 00 @shc 5.1r08 -noextra */
typedef unsigned char Uint8;
typedef unsigned short Uint16;
typedef unsigned int Uint32;
typedef int Sint32;
typedef struct {
    Uint32 function;
    Uint8 fd[3][4];
    Uint8 is_root;
    Uint8 area_code;
    Uint8 connector_dir[2];
    char product_name[32];
    char license[64];
    Uint16 stdby_pow;
    Uint16 max_pow;
} KDS_DEVICEINFO;
typedef struct {
    Uint16 partition;
    Uint16 blocksize;
    Uint16 writecount;
    Uint8 direction;
    Uint8 normally;
} KDS_LCDINFO;
extern const KDS_DEVICEINFO *kdGetDeviceInfo(Sint32 device);
extern Sint32 kdSetBlockWrite(Sint32 device, Sint32 func, Sint32 pt, Sint32 phase, Sint32 block,
                              const void *src, Sint32 size);
extern Sint32 kdDevGetLCDInfo(KDS_LCDINFO *sinfo, const KDS_DEVICEINFO *info);
extern const Uint8 pdgLcdNo[24];
extern void pdVmsLcdBltAsm(void *dst, const void *src);
extern void pdVmsLcdBltAsmFlipH(void *dst, const void *src);
extern void pdVmsLcdBltAsmFlipV(void *dst, const void *src);
extern void pdVmsLcdBltAsmFlipHV(void *dst, const void *src);
extern Uint8 pdgVmsWork[8][192];
int pdVmsLcdWrite(unsigned int port, void *data, unsigned int flag);
int pdVmsLcdWrite1(unsigned int port, void *data);
int pdVmsLcdIsReady(unsigned int port);
void pdVmsLcdBlt(void *dst, const void *src, unsigned int flag);

int pdVmsLcdWrite(unsigned int port, void *data, unsigned int flag)
{
    Uint8 *image;
    Sint32 err;
    if (!pdVmsLcdIsReady(port)) {
        return (-2);
    }
    image = pdgVmsWork[pdgLcdNo[port]];
    pdVmsLcdBlt(image, data, flag);
    err = kdSetBlockWrite(port, 0x00000004, 0, 0, 0, image, (192 / 4));
    if (err < 0) {
        return (-1);
    }
    return 0;
}

int pdVmsLcdWrite1(unsigned int port, void *data)
{
    Sint32 err;
    if (!pdVmsLcdIsReady(port)) {
        return (-2);
    }
    err = kdSetBlockWrite(port, 0x00000004, 0, 0, 0, data, (192 / 4));
    if (err < 0) {
        return (-1);
    }
    return 0;
}

int pdVmsLcdIsReady(unsigned int port)
{
    const KDS_DEVICEINFO *info;
    KDS_LCDINFO lcd;
    Sint32 err;
    info = kdGetDeviceInfo(port);
    err = kdDevGetLCDInfo(&lcd, info);
    if (err < 0) {
        return 0;
    }
    if (info->function != (0x00000002 | 0x00000004 | 0x00000008)) {
        return 0;
    }
    if (lcd.partition != 1) {
        return 0;
    }
    if (lcd.blocksize != 192) {
        return 0;
    }
    if (lcd.writecount != 1) {
        return 0;
    }
    if (lcd.direction != 0) {
        return 0;
    }
    if (lcd.normally != 0) {
        return 0;
    }
    return 1;
}

void pdVmsLcdBlt(void *dst, const void *src, unsigned int flag)
{
    switch (flag) {
    case 1:
        pdVmsLcdBltAsmFlipH(dst, src);
        break;
    case 2:
        pdVmsLcdBltAsmFlipV(dst, src);
        break;
    case 3:
        pdVmsLcdBltAsmFlipHV(dst, src);
        break;
    default:
        pdVmsLcdBltAsm(dst, src);
        break;
    }
}
