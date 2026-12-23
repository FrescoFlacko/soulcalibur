/* @unit 8c22dbd0-8c22e018 @fill 00 @shc 5.1r08 -noextra */
/* Adapted from the corresponding SA2 Shinobi SDK translation unit. */

typedef struct {
    unsigned char on;
    unsigned char old;
    unsigned char connect;
    unsigned char remove;
    unsigned char response;
    unsigned char dst_ap;
    unsigned char src_ap;
    unsigned char datasize;
    void *recvdata;
    long errcode;
    unsigned long reserved[2];
} KDS_DEVICE;
typedef struct {
    unsigned long function;
    unsigned char fd[3][4];
    unsigned char is_root;
    unsigned char area_code;
    unsigned char connector_dir[2];
    char product_name[32];
    char license[64];
    unsigned short stdby_pow;
    unsigned short max_pow;
} KDS_DEVICEINFO;
typedef struct {
    unsigned long vn;
    unsigned long se;
} KDS_VIBRATIONINFO;
const KDS_DEVICEINFO *kdGetDeviceInfo(long device);
long kdSetBlockWrite(long device, long func, long pt, long phase,
                       long block, const void *src, long size);
long kdDevGetVibrationInfo(KDS_VIBRATIONINFO *sinfo,
                             const KDS_DEVICEINFO *info);
typedef void (*KD_CALLBACK)(long device, long seqno, KDS_DEVICE *dev,
                            KDS_DEVICEINFO *info);
long kdSetSetCondition(long device, long func, const void *buf,
                         long size);
long kdSetGetMediaInfoEx(long device, long func, long pt,
                           KD_CALLBACK cbfunc);
typedef struct {
    unsigned char unit;
    unsigned char flag;
    signed char power;
    unsigned char freq;
    unsigned char inc;
    unsigned char reserved[3];
} PDS_VIBPARAM;
typedef struct {
    unsigned char units;
    unsigned char se_units;
} PDS_VIBINFO;
typedef struct {
    unsigned char position;
    unsigned char axis;
    unsigned char pow_enable;
    unsigned char cont_enable;
    unsigned char dir_enable;
    unsigned char wave_enable;
    unsigned char min_freq;
    unsigned char max_freq;
} PDS_VIBUNITINFO;
typedef long (*PD_VIBCALLBACK)(long stat, unsigned long param);
typedef long (*PD_VIBENUMUNITCALLBACK)(unsigned long unit, long stat,
                                         PDS_VIBUNITINFO *info, unsigned long param);
struct vib_media_info {
    unsigned long header;
    unsigned long function;
    unsigned char description[4];
};
struct vib_port {
    long busy;
    PDS_VIBUNITINFO *unit_info;
    unsigned long param;
    PD_VIBCALLBACK info_func;
    PD_VIBENUMUNITCALLBACK unit_func;
    unsigned long unit;
    PDS_VIBINFO info;
};
long pdVibSetUnitInfo(long device, long seqno, const KDS_DEVICE *dev,
                        const KDS_DEVICEINFO *info, PDS_VIBUNITINFO *unit_info,
                        unsigned long *unit);
void pdVibGetUnitInfoCallback(long device, long seqno, KDS_DEVICE *dev,
                              KDS_DEVICEINFO *info);
void pdVibEnumUnitCallback(long device, long seqno, KDS_DEVICE *dev,
                           KDS_DEVICEINFO *info);
extern struct vib_port pdgVib[24];
extern const unsigned char k_pd_vib_parent_ports[24]; /* vib_root_ports */
extern const unsigned char k_pd_vib_directions[4 * 4]; /* vib_directions */

long pdVibIsReady(unsigned long port)
{
    const KDS_DEVICEINFO *info;
    info = kdGetDeviceInfo(port);
    return (info->function & 0x00000100) ? 1 : 0;
}

long pdVibSetStopTime(unsigned long port, unsigned char *unit, unsigned char *time, unsigned long num)
{
    unsigned long block[5];
    unsigned char *to;
    unsigned short units;
    unsigned long i;
    unsigned long words;
    long err;
    if (!pdVibIsReady(port)) {
        return (-2);
    }
    block[0] = block[1] = block[2] = block[3] = block[4] = 0;
    to = (unsigned char *)block;
    units = 0;
    for (i = 0; i < num; i++) {
        units |= 1 << *unit++;
    }
    *to++ = units >> 8;
    *to++ = units;
    for (i = 0; i < num; i++) {
        *to++ = *time++;
    }
    words = num + 2;
    words = (words + 4 - 1) / 4;
    err = kdSetBlockWrite(port, 0x00000100, 0, 0, 0, block, words);
    if (err < 0) {
        return (-1);
    }
    return 0;
}

long pdVibStart(unsigned long port, const PDS_VIBPARAM *param, unsigned long numunits)
{
    unsigned char condition[16 * 4];
    unsigned char *to;
    unsigned long i;
    signed char power;
    unsigned char level;
    unsigned char flag;
    long err;
    if (!pdVibIsReady(port)) {
        return (-2);
    }
    to = condition;
    for (i = 0; i < numunits; i++, param++) {
        flag = param->flag;
        *to++ = (param->unit << 4) | (flag & (1 << 0));
        power = param->power;
        if (!(flag & ((1 << 3) | (1 << 7)))) {
            if (power == 1) {
                power = 2;
            }
            if (power == -1) {
                power = -2;
            }
        }
        if (power > 0) {
            level = (power << 4) & 0x70;
        } else if (power < 0) {
            level = -power & 0x07;
        } else {
            level = 0;
        }
        level |= flag & ((1 << 3) | (1 << 7));
        *to++ = level;
        *to++ = param->freq;
        *to++ = (flag & ((1 << 3) | (1 << 7))) ? param->inc : 0;
    }
    err = kdSetSetCondition(port, 0x00000100, condition, numunits);
    if (err < 0) {
        return (-1);
    }
    return 0;
}

long pdVibGetInfo(unsigned long port, PDS_VIBINFO *info)
{
    KDS_VIBRATIONINFO vib;
    long err;
    err = kdDevGetVibrationInfo(&vib, kdGetDeviceInfo(port));
    if (err < 0) {
        return (-2);
    }
    info->units = vib.vn;
    info->se_units = vib.se;
    return 0;
}

long pdVibSetUnitInfo(long device, long seqno, const KDS_DEVICE *dev,
                        const KDS_DEVICEINFO *info, PDS_VIBUNITINFO *unit_info,
                        unsigned long *unit)
{
    const unsigned char *data;
    unsigned char bits;
    long err;
    if (!(info->function & 0x00000100) ||
        dev->response != 0x08) {
        err = (-2);
    } else {
        data = ((const struct vib_media_info *)dev->recvdata)->description;
        if (unit != ((void *)0)) {
            *unit = (data[0] >> 4) & 15;
        }
        bits = data[1];
        unit_info->position = (data[0] >> 2) & 3;
        unit_info->axis = data[0] & 3;
        unit_info->pow_enable = (bits & 0x80) ? 1 : 0;
        unit_info->cont_enable = (bits & 0x40) ? 1 : 0;
        unit_info->dir_enable = (bits & 0x20) ? 1 : 0;
        unit_info->wave_enable = (bits & 0x10) ? 1 : 0;
        switch (bits & 0x0f) {
        case 0:
            unit_info->min_freq = data[2];
            unit_info->max_freq = data[3];
            break;
        case 1:
            unit_info->min_freq = data[2];
            unit_info->max_freq = data[2];
            break;
        case 15:
            unit_info->min_freq = 0;
            unit_info->max_freq = 0;
            break;
        default:
            unit_info->min_freq = 0xff;
            unit_info->max_freq = 0xff;
            break;
        }
        err = 0;
    }
    return err;
}

void pdVibGetUnitInfoCallback(long device, long seqno, KDS_DEVICE *dev,
                              KDS_DEVICEINFO *info)
{
    struct vib_port *vib = &pdgVib[device];
    long err;
    if (vib->info_func != ((void *)0)) {
        err = pdVibSetUnitInfo(device, seqno, dev, info, vib->unit_info, ((void *)0));
        vib->info_func(err, vib->param);
    }
}

void pdVibEnumUnitCallback(long device, long seqno, KDS_DEVICE *dev,
                           KDS_DEVICEINFO *info)
{
    struct vib_port *vib = &pdgVib[device];
    unsigned long unit;
    PDS_VIBUNITINFO unit_info;
    long err;
    vib->busy = (0);
    if (vib->unit_func != ((void *)0)) {
        err = pdVibSetUnitInfo(device, seqno, dev, info, &unit_info, &unit);
        vib->unit_func(unit, err, &unit_info, vib->param);
    }
    if (err == 0 && vib->info.units > vib->unit) {
        vib->unit++;
        kdSetGetMediaInfoEx(device, 0x00000100, vib->unit,
                            pdVibEnumUnitCallback);
    }
}

long pdVibEnumerateUnit(unsigned long port, long (*func)(unsigned long, long, PDS_VIBUNITINFO *, unsigned long),
                          unsigned long param)
{
    struct vib_port *vib = &pdgVib[port];
    long err;
    if (vib->busy) {
        err = (-1);
    } else {
        vib->busy = (1);
        vib->unit_info = ((void *)0);
        vib->param = param;
        vib->info_func = ((void *)0);
        vib->unit_func = func;
        vib->unit = 1;
        err = pdVibGetInfo(port, &vib->info);
        if (err >= 0) {
            err = kdSetGetMediaInfoEx(port, 0x00000100, 1,
                                      pdVibEnumUnitCallback);
            if (err < 0) {
                vib->busy = (0);
                err = (-1);
            } else {
                err = 0;
            }
        }
    }
    return err;
}

/* pdVibGetDirection */
long pdVibGetDirection(unsigned long port)
{
    const KDS_DEVICEINFO *root;
    const KDS_DEVICEINFO *pack;
    long socket;
    root = kdGetDeviceInfo(k_pd_vib_parent_ports[port]);
    pack = kdGetDeviceInfo(port);
    switch (port) {
    case 2:
    case 8:
    case 14:
    case 20:
        socket = 1;
        break;
    default:
        socket = 0;
        break;
    }
    return k_pd_vib_directions[(4 * root->connector_dir[socket]) +
                          pack->connector_dir[0]];
}
