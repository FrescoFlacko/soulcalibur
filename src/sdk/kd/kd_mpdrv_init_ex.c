/* @unit 8c23f890-8c240100 @fill 00 @shc 5.1r13 -noextra */
typedef unsigned char Uint8;
typedef unsigned short Uint16;
typedef unsigned int Uint32;
typedef int Sint32;
typedef Sint32 Bool;
typedef struct {
    Uint8 lmon;
    Uint8 lmold;
    Uint8 lmcon;
    Uint8 lmremv;
    Uint32 playcount;
} KDS_PORT;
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
extern const Sint32 kdgGunModeTimeout;
struct maple_device {
    Uint8 on;
    Uint8 old;
    Uint8 connect;
    Uint8 remove;
    Uint8 command;
    Uint8 old_command;
    Uint8 queued;
    Uint8 sent;
    Uint8 response;
    Uint8 dst_ap;
    Uint8 src_ap;
    Uint8 datasize;
    Uint8 changed;
    Uint8 recognized;
    Uint8 align_0e[2];
    void *recvdata;
    Sint32 errcode;
    Sint32 queued_seq;
    Sint32 sent_seq;
    Sint32 done_seq;
    Uint32 retries;
    Uint8 reserved_28[4];
};
struct mp_context {
    Uint32 tag_port;
    KDS_PORT port[4];
    Uint32 tag_dev;
    struct maple_device device[24];
    Uint32 tag_info;
    KDS_DEVICEINFO info[24];
    Uint32 tag_enbl;
    char enable[24];
    Uint32 tag_stat;
    Sint32 gunmode;
    Sint32 active_gunmode;
    Uint8 reserved_fb4[8];
    Sint32 autoflash;
    Sint32 received;
    Uint32 sendbuf;
    Uint32 recvbuf;
    Uint32 *last_cmd;
    Uint8 reserved_fd0[8];
    Sint32 last_cmd_words;
    Sint32 send_size;
    Sint32 next_seq;
    Uint32 tag_radr;
    struct {
        Uint32 *d[24];
    } recv_data[2];
    Uint8 *send_frame[2];
    void *last_send;
    Sint32 recv_side;
    Sint32 send_side;
    Uint32 tag_tout;
    Sint32 timeout;
    Sint32 swapmode;
    Sint32 debugmode;
    Sint32 nopcount;
    Sint32 speed;
    Uint32 tag_drqc;
    Uint32 dreqcount;
    Uint32 rootplay;
    Sint32 optimize;
    Sint32 nops;
    Bool recv_pending;
    Uint32 reserved_10ec;
    Uint32 tag_func;
    volatile Sint32 *reg;
    Uint32 tag_end;
};
extern char *_mp_SemaphoreAddress;
extern struct mp_context _mp_Context;
extern struct mp_context *_mp;
extern const Sint32 _mp_RootDeviceNo[4];
extern const Sint32 k_mpdrv_version_major;
extern const Sint32 k_mpdrv_version_minor;
extern void mpdrv_init_globals(void);
extern Sint32 mpdrv_insertnop(Sint32 count);
extern Sint32 mpdrv_set_end_ns(void);
extern Sint32 mpdrv_check_port(Sint32 port);
extern Sint32 mpdrv_make_devicedata(Sint32 device, Sint32 port);
extern void *mpdrv_v2p(void *addr);
extern Sint32 mpdrv_set_dreq_ns(Sint32 device);
extern Sint32 mpdrv_set_allstatreq_ns(Sint32 device);
extern Sint32 mpdrv_set_dreset_ns(Sint32 device);
extern Sint32 mpdrv_set_dkill_ns(Sint32 device);
extern Sint32 mpdrv_set_getcond_ns(Sint32 device, Sint32 func);
extern Uint32 syTmrGetCount(void);
extern Uint32 syTmrDiffCount(Uint32 count1, Uint32 count2);
typedef char *va_list;
extern int vsprintf(char *s, const char *format, va_list arg);
extern void (*_mpdrv_dbg_out)(const char *text);
extern const char k_mpdrv_frame_semaphore_error[];
extern char mpdrv_dpf_buffer[256];
typedef const struct maple_device *sa2_c_maple_device_p1;
long mpdrv_init_ex(long *devmap, void **recvbuf, void *sendbuf, long num);
long shinobi_frame_make(void);
long mpdrv_frame_send(void);
long mpdrv_frame_recv_pre(void);
long mpdrv_frame_recv_post(void);
long mpdrv_frame_recv_main(void);
long mpdrv_exit(void);
void mpdrv_dpf(const char *format, ...);
sa2_c_maple_device_p1 mpdrv_get_device(long device);
const KDS_DEVICEINFO *mpdrv_get_deviceinfo(long device);
const KDS_PORT *mpdrv_get_portstatus(long port);
long mpdrv_stat(long device, long seqno);
long mpdrv_ischanged(long device);
void mpdrv_recognize(long device);
void mpdrv_timeout(long value);
long mpdrv_get_timeout(void);
void mpdrv_swapmode(long value);
long mpdrv_get_swapmode(void);
void mpdrv_nopcount(long value);
long mpdrv_get_nopcount(void);
void mpdrv_speed(long value);
long mpdrv_get_speed(void);
void mpdrv_get_version(long *major, long *minor);
void mpdrv_debugmode(long value);
long mpdrv_get_debugmode(void);
void mpdrv_dreqcount(long value);
long mpdrv_get_dreqcount(void);
void mpdrv_optimize(long value);
long mpdrv_get_optimize(void);
void *mpdrv_get_lastsendaddr(void);
void mpdrv_rootplay(long value);
long mpdrv_get_rootplay(void);
void mpdrv_gunmode(long value);
long mpdrv_get_gunmode(void);

long mpdrv_init_ex(long *devmap, void **recvbuf, void *sendbuf, long num)
{
    Sint32 i;
    Sint32 device;
    Uint32 area;
    _mp = &_mp_Context;
    _mp->sendbuf = (Uint32)sendbuf;
    _mp->recvbuf = (Uint32)recvbuf;
    if (_mp->sendbuf & (32 - 1)) {
        _mp->sendbuf += 32;
        _mp->sendbuf &= ~(32 - 1);
    }
    if (_mp->recvbuf & (32 - 1)) {
        _mp->recvbuf += 32;
        _mp->recvbuf &= ~(32 - 1);
    }
    _mp->sendbuf |= 0xa0000000;
    _mp->recvbuf |= 0xa0000000;
    mpdrv_init_globals();
    for (i = 0; i < 24; i++) {
        _mp->recv_data[0].d[i] = ((void *)0);
        _mp->recv_data[1].d[i] = ((void *)0);
    }
    for (i = 0; i < num; i++) {
        area = (Uint32)recvbuf[i];
        if (area & (32 - 1)) {
            area += 32;
            area &= ~(32 - 1);
        }
        area |= 0xa0000000;
        device = devmap[i];
        _mp->recv_data[0].d[device] = (Uint32 *)area;
        _mp->recv_data[1].d[device] = (Uint32 *)(area + 0x400);
    }
    _mp->send_frame[0] = (Uint8 *)_mp->sendbuf;
    _mp->send_frame[1] = (Uint8 *)(_mp->sendbuf + (num * 0x400));
    _mp->last_cmd = (Uint32 *)_mp->send_frame[0];
    for (i = 0; i < 24; i++) {
        _mp->enable[i] = 0;
    }
    for (i = 0; i < num; i++) {
        device = devmap[i];
        switch (device) {
        case 0:
        case 6:
        case 12:
        case 18:
            _mp->enable[device] = 'r';
            break;
        default:
            _mp->enable[device] = 'e';
            break;
        }
    }
    for (i = 0; i < 4; i++) {
        if (_mp->enable[_mp_RootDeviceNo[i]]) {
            mpdrv_set_dreq_ns(_mp_RootDeviceNo[i]);
        }
    }
    mpdrv_set_end_ns();
    _mp->received = 1;
    _mp->reg[35] = 0x6155404f;
    _mp->reg[4] = 0;
    _mp->reg[32] = _mp->timeout | _mp->speed;
    _mp->reg[5] = 1;
    return 0;
}

long shinobi_frame_make(void)
{
    Sint32 device;
    Sint32 func;
    struct maple_device *dev = _mp->device;
    KDS_DEVICEINFO *info = _mp->info;
    if (_mp->nops > 0) {
        mpdrv_insertnop(_mp->nops);
    }
    for (device = 0; device < 24; device++, dev++, info++) {
        if (!_mp->enable[device]) {
            continue;
        }
        if (dev->queued) {
            continue;
        }
        switch (dev->command) {
        case 1:
            mpdrv_set_dreq_ns(device);
            break;
        case 2:
            mpdrv_set_allstatreq_ns(device);
            break;
        case 3:
            mpdrv_set_dreset_ns(device);
            break;
        case 4:
            mpdrv_set_dkill_ns(device);
            break;
        case 9:
            func = info->function;
            if (func & 0x00000001) {
                func = 0x00000001;
            }
            mpdrv_set_getcond_ns(device, func);
            break;
        case 10:
        case 11:
        case 12:
        case 13:
        case 0:
        case 0xff:
            break;
        default:
            break;
        }
    }
    mpdrv_set_end_ns();
    return 0;
}

long mpdrv_frame_send(void)
{
    Sint32 device;
    struct maple_device *dev;
    if (_mp->received != 1) {
        return (-3);
    }
    if (_mp->reg[6] & 1) {
        return (-1);
    }
    if (!_builtin_tas(_mp_SemaphoreAddress)) {
        mpdrv_dpf(k_mpdrv_frame_semaphore_error);
        return (-2);
    }
    if (_mp->active_gunmode != _mp->gunmode) {
        _mp->active_gunmode = _mp->gunmode;
        if (_mp->gunmode) {
            _mp->timeout = ((Uint32)((kdgGunModeTimeout * 1000) / 20) << 16);
            _mp->reg[5] = 0;
            _mp->reg[32] = _mp->timeout | _mp->speed;
            _mp->reg[5] = 1;
        } else {
            _mp->timeout = ((Uint32)(50000) << 16);
            _mp->reg[5] = 0;
            _mp->reg[32] = _mp->timeout | _mp->speed;
            _mp->reg[5] = 1;
        }
    }
    shinobi_frame_make();
    _mp->last_send = _mp->send_frame[_mp->send_side];
    _mp->reg[1] = (Sint32)mpdrv_v2p(_mp->send_frame[_mp->send_side]);
    _mp->reg[6] = 1;
    _mp->last_cmd_words = 0;
    _mp->send_side ^= 1;
    _mp->last_cmd = (Uint32 *)_mp->send_frame[_mp->send_side];
    _mp->recv_side ^= 1;
    _mp->send_size = 0;
    dev = _mp->device;
    for (device = 0; device < 24; device++, dev++) {
        if (_mp->enable[device]) {
            dev->sent = dev->queued;
            dev->queued = 0;
            dev->sent_seq = dev->queued_seq;
            dev->queued_seq = 0;
        }
    }
    _mp->received = 0;
    *_mp_SemaphoreAddress = 0;
    return 0;
}

long mpdrv_frame_recv_pre(void)
{
    if (_mp->received) {
        return (-3);
    }
    if (_mp->reg[6] & 1) {
        return (-1);
    }
    if (!_builtin_tas(_mp_SemaphoreAddress)) {
        mpdrv_dpf(k_mpdrv_frame_semaphore_error);
        return (-2);
    }
    return 0;
}

long mpdrv_frame_recv_post(void)
{
    _mp->received = 1;
    *_mp_SemaphoreAddress = 0;
    return 0;
}

long mpdrv_frame_recv_main(void)
{
    Sint32 port;
    Sint32 socket;
    for (port = 0; port < 4; port++) {
        if (!_mp->enable[_mp_RootDeviceNo[port]]) {
            continue;
        }
        mpdrv_check_port(port);
        for (socket = 0; socket < (24 / 4); socket++) {
            if (_mp->enable[(port * (24 / 4)) + socket]) {
                mpdrv_make_devicedata((port * (24 / 4)) + socket, port);
            }
        }
    }
    return 0;
}

long mpdrv_exit(void)
{
    Uint32 start = syTmrGetCount();
    while (_mp->reg[6] & 1) {
        if ((Sint32)syTmrDiffCount(start, syTmrGetCount()) > 100000) {
            break;
        }
    }
    _mp->reg[6] = 0;
    _mp->reg[5] = 0;
    _mp->reg[4] = 0;
    _mp->reg[35] = 0x6155404f;
    _mp->reg[32] = ((Uint32)(50000) << 16);
    _mp->reg[1] = 0x0cff0000;
    start = syTmrGetCount();
    while (_mp->reg[6] & 1) {
        if ((Sint32)syTmrDiffCount(start, syTmrGetCount()) > 17000) {
            break;
        }
    }
    return 0;
}

void mpdrv_dpf(const char *format, ...)
{
    va_list args;
    if (_mp->debugmode) {
        ((void)((args) =
                    ((int)(((char *)&(format)) + (sizeof(format))) % 4U
                         ? ((char *)&(format)) + (sizeof(format)) + (4U - ((sizeof(format)) % 4U))
                         : ((char *)&(format)) + (sizeof(format)))));
        vsprintf(mpdrv_dpf_buffer, format, args);
        if (_mpdrv_dbg_out != ((void *)0)) {
            _mpdrv_dbg_out(mpdrv_dpf_buffer);
        }
    }
}

sa2_c_maple_device_p1 mpdrv_get_device(long device)
{
    return &_mp->device[device];
}

const KDS_DEVICEINFO *mpdrv_get_deviceinfo(long device)
{
    return &_mp->info[device];
}

/* mpdrv_get_portstatus */
const KDS_PORT *mpdrv_get_portstatus(long port)
{
    return &_mp->port[port];
}

long mpdrv_stat(long device, long seqno)
{
    const struct maple_device *dev = mpdrv_get_device(device);
    if (dev->done_seq == seqno) {
        return 1;
    }
    return 0;
}

long mpdrv_ischanged(long device)
{
    const struct maple_device *dev = mpdrv_get_device(device);
    return dev->changed;
}

void mpdrv_recognize(long device)
{
    struct maple_device *dev = (struct maple_device *)mpdrv_get_device(device);
    dev->recognized = 1;
}

void mpdrv_timeout(long value)
{
    _mp->timeout = ((Uint32)(value) << 16);
}

long mpdrv_get_timeout(void)
{
    return (Uint16)(_mp->timeout >> 16);
}

void mpdrv_swapmode(long value)
{
    _mp->swapmode = value & 1;
}

long mpdrv_get_swapmode(void)
{
    return _mp->swapmode;
}

void mpdrv_nopcount(long value)
{
    _mp->nopcount = value;
}

long mpdrv_get_nopcount(void)
{
    return _mp->nopcount;
}

void mpdrv_speed(long value)
{
    _mp->speed = value;
}

long mpdrv_get_speed(void)
{
    return _mp->speed;
}

/* mpdrv_get_version */
void mpdrv_get_version(long *major, long *minor)
{
    if (major != ((void *)0)) {
        *major = k_mpdrv_version_major;
    }
    if (minor != ((void *)0)) {
        *minor = k_mpdrv_version_minor;
    }
}

void mpdrv_debugmode(long value)
{
    _mp->debugmode = value;
}

long mpdrv_get_debugmode(void)
{
    return _mp->debugmode;
}

void mpdrv_dreqcount(long value)
{
    _mp->dreqcount = value;
}

long mpdrv_get_dreqcount(void)
{
    return _mp->dreqcount;
}

void mpdrv_optimize(long value)
{
    _mp->optimize = value;
    _mp->nops = value;
}

long mpdrv_get_optimize(void)
{
    return _mp->nops;
}

/* maple_driver_read_work_10b0 */
void *mpdrv_get_lastsendaddr(void)
{
    return _mp->last_send;
}

void mpdrv_rootplay(long value)
{
    _mp->rootplay = value;
}

long mpdrv_get_rootplay(void)
{
    return _mp->rootplay;
}

void mpdrv_gunmode(long value)
{
    _mp->gunmode = value;
}

long mpdrv_get_gunmode(void)
{
    return _mp->active_gunmode;
}
