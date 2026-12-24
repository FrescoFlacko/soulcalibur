/* @unit 8c21f360-8c21fa10 @fill 00 @shc 5.1r13 -noextra */
extern char k_pd_no_device_name[];
typedef unsigned char U8;
typedef unsigned int U32;
typedef struct {
    int id, support;
    U32 on;
    int off, press, release;
    short r, l, x1, y1, x2, y2;
    void *name;
    int extend, old;
    int info;
} PdPeripheral;
extern int pdgEnableSupport;
extern int pdgKaedeInitFlag;
extern int pdgGunMode;
extern PdPeripheral pd_peripheral_table[24];
extern int pdgPerError[24];
extern int pdgLogic;
extern unsigned char pdgThOn;
extern unsigned char pdgThOff;
extern signed char pd_right_trigger_latch[24];
extern signed char pd_left_trigger_latch[24];
extern void *memset(void *, int, unsigned int);
extern int kdInitSystem(int, int);
extern int kdInitSystemEx(int, int, int, int);
extern int kdGetDeviceInfo(int);
extern int kdGetDevice(int);
void pd_peripheral_reset_state(PdPeripheral *per);

void pdInitPeripheral(int mode, int a5, int a6)
{
    int i;
    pdgLogic = mode;
    pdgKaedeInitFlag = 0;
    pdgEnableSupport = 1;
    pdgGunMode = 0;
    memset(pd_peripheral_table, 0, sizeof(pd_peripheral_table));
    if (a6 && a5) {
        pdgKaedeInitFlag = 1;
        kdInitSystem(a5, a6);
    }
    for (i = 0; i < 24; i++) {
        pd_peripheral_table[i].info = kdGetDeviceInfo(i);
        pd_peripheral_reset_state(&pd_peripheral_table[i]);
        pdgPerError[i] = 0;
        pd_right_trigger_latch[i] = 0;
        pd_left_trigger_latch[i] = 0;
    }
    pdgThOn = 0xc0;
    pdgThOff = 0xa0;
}

void pdInitPeripheralEx(int mode, int a5, int a6, int a7, int a8)
{
    int i;
    pdgLogic = mode;
    pdgKaedeInitFlag = 0;
    pdgEnableSupport = 1;
    pdgGunMode = 0;
    memset(pd_peripheral_table, 0, sizeof(pd_peripheral_table));
    if (a7 && a6) {
        pdgKaedeInitFlag = 1;
        kdInitSystemEx(a5, a6, a7, a8);
    }
    for (i = 0; i < 24; i++) {
        pd_peripheral_table[i].info = kdGetDeviceInfo(i);
        pd_peripheral_reset_state(&pd_peripheral_table[i]);
        pdgPerError[i] = 0;
        pd_right_trigger_latch[i] = 0;
        pd_left_trigger_latch[i] = 0;
    }
    pdgThOn = 0xc0;
    pdgThOff = 0xa0;
}

void pd_peripheral_reset_state(PdPeripheral *per)
{
    per->id = 0;
    per->support = 0;
    if (pdgLogic == 0) {
        per->on = 0;
        per->off = -1;
        per->press = 0;
        per->release = 0;
    } else {
        per->on = -1;
        per->off = 0;
        per->press = -1;
        per->release = -1;
    }
    per->r = 0;
    per->l = 0;
    per->y2 = 0;
    per->x2 = 0;
    per->y1 = 0;
    per->x1 = 0;
    per->extend = 0;
    per->name = (void *)k_pd_no_device_name;
}

void pd_peripheral_decode_buttons(PdPeripheral *out, U8 *data, int unit)
{
    U32 buttons;
    data = *(U8 **)(data + 8) + 8;
    buttons = data[0] | ((U32)data[1] << 8) | 0xffff0000;
    if ((U32)(int)(signed char)data[3] >= (U32)(int)(signed char)pdgThOn) {
        buttons &= ~0x20000;
        pd_right_trigger_latch[unit] = 1;
    } else if ((U32)(int)(signed char)data[3] <= (U32)(int)(signed char)pdgThOff) {
        buttons |= 0x20000;
        pd_right_trigger_latch[unit] = 0;
    } else if (pd_right_trigger_latch[unit])
        buttons &= ~0x20000;
    if ((U32)(int)(signed char)data[2] >= (U32)(int)(signed char)pdgThOn) {
        buttons &= ~0x10000;
        pd_left_trigger_latch[unit] = 1;
    } else if ((U32)(int)(signed char)data[2] <= (U32)(int)(signed char)pdgThOff) {
        buttons |= 0x10000;
        pd_left_trigger_latch[unit] = 0;
    } else if (pd_left_trigger_latch[unit])
        buttons &= ~0x10000;
    if (!pdgLogic)
        buttons ^= 0xffffffff;
    out->on = buttons;
    out->r = (out->support & 0x10000) ? data[2] : 0;
    out->l = (out->support & 0x20000) ? data[3] : 0;
    out->x1 = (out->support & 0x40000) ? data[4] - 128 : 0;
    out->y1 = (out->support & 0x80000) ? data[5] - 128 : 0;
    out->x2 = (out->support & 0x100000) ? data[6] - 128 : 0;
    out->y2 = (out->support & 0x200000) ? data[7] - 128 : 0;
}

typedef struct {
    U32 flags;
    char reserved[16];
    char data[1];
} KdDeviceInfo;
extern int kdDevGetControllerInfo(U32 *, KdDeviceInfo *);
extern int kdGetDriverMode(int);
extern void pdExecPeripheralServerUser(void);
extern int k_pd_exec_server_on;

U32 pd_peripheral_pack_capabilities(unsigned int flags)
{
    U32 buttons = (flags >> 10) & 0x003fff00;
    if (flags & 0x20000)
        buttons |= 0xf0;
    if (flags & 0x10000)
        buttons |= 0x0f;
    return buttons;
}

void pd_peripheral_read_controller_info(PdPeripheral *out, KdDeviceInfo *info)
{
    U32 state;

    /* Without controller bit 0 the SDK retains the existing scratch word. */
    if ((info->flags & 1) && kdDevGetControllerInfo(&state, info) < 0) {
        out->support = 0;
        out->id = 0;
        return;
    }
    if (kdGetDriverMode(5) == 1)
        out->support = pd_peripheral_pack_capabilities(state);
    else
        out->support = state;
    out->id = out->support;
    out->name = info->data;
}

U32 pd_peripheral_device_type_status(PdPeripheral *out, KdDeviceInfo *info, U8 *device)
{
    switch (device[4]) {
    case 0xfc:
        return 0xff0000fc;
    case 0xff:
    case 8:
    case 5:
    case 6:
    case 0:
        return 0;
    default:
        return 0xff000000;
    }
}

void pdExecPeripheralServer(void)
{
    if (k_pd_exec_server_on)
        pdExecPeripheralServerUser();
}

extern void pd_kbd_read_data(int port, PdPeripheral *out, U8 *device, KdDeviceInfo *info);

/* pdExecPeripheralServerUser */
void pdExecPeripheralServerUser(void)
{
    int port;
    register int invert = -1;
    int gun_port = 0;
    for (port = 0; port < 24; ++port) {
        U8 *device = (U8 *)kdGetDevice(port);
        KdDeviceInfo *info = (KdDeviceInfo *)kdGetDeviceInfo(port);
        PdPeripheral *out = &pd_peripheral_table[port];

        out->info = (int)info;
        out->old = out->on;
        pdgPerError[port] = pd_peripheral_device_type_status(out, info, device);
        if (port % 6 == 0) {
            if ((info->flags & 33) && device[2] == 0 && device[4] == 8) {
                pd_peripheral_read_controller_info(out, info);
                pd_peripheral_decode_buttons(out, device, port);
            } else if ((info->flags & 64) && device[2] == 0 && device[4] == 8) {
                pd_kbd_read_data(gun_port, out, device, info);
            } else {
                pd_peripheral_reset_state(out);
            }
            out->off = ~out->on;
            if (!pdgLogic) {
                U32 changed = out->old ^ out->on;
                out->press = out->on & changed;
                out->release = changed & out->off;
            } else {
                U32 changed = out->old ^ out->on;
                changed ^= invert;
                out->press = out->on | changed;
                out->release = changed | out->off;
            }
            gun_port++;
        } else {
            out->name = info->data;
        }
    }
}

PdPeripheral *pdGetPeripheral(int port)
{
    return &pd_peripheral_table[port];
}

extern void kdExitSystem(void);
extern int kdSetDriverMode(int, int);
extern void kdSetHandler(int, int);
extern void kdGetGunPosition(short *, short *); /* kdGetGunPosition */
extern int kdGetGunLatchedPort(void);
extern int pdgGunHandlerNo;
extern const int pd_gun_latched_ports[];

void pdExitPeripheral(void)
{
    register PdPeripheral *p;
    register int *errors;

    if (pdgKaedeInitFlag)
        kdExitSystem();
    memset(&pd_peripheral_table, 0, sizeof(pd_peripheral_table));
    p = pd_peripheral_table;
    errors = pdgPerError;
    do {
        pd_peripheral_reset_state(p);
        ++p;
        *errors++ = 0;
    } while (p < pd_peripheral_table + 24);
}

/* pdGetPeripheralError */
int pdGetPeripheralError(int port)
{
    return pdgPerError[port];
}

int pdGetPeripheralInfo(int port)
{
    unsigned int slot = port;
    return kdGetDeviceInfo(slot++);
}

/* pdSetMode */
void pdSetMode(int mode)
{
    kdSetDriverMode(5, mode);
}

/* pdGetMode */
void pdGetMode(void)
{
    kdGetDriverMode(5);
}

/* pdSetOptimize */
void pdSetOptimize(int enabled)
{
    kdSetDriverMode(0, enabled);
}

void pdGetOptimize(void)
{
    int driver_mode = kdGetDriverMode(0);
    (void)driver_mode;
}

/* pdSetThreshold */
void pdSetThreshold(unsigned char on, unsigned char off)
{
    pdgThOn = on;
    pdgThOff = off;
}

void pdGunEnter(int port_mask)
{
    if (port_mask) {
        kdSetDriverMode(8, port_mask);
        kdSetDriverMode(9, -1);
        pdgGunMode = port_mask;
    }
}

void pdGunLeave(void)
{
    kdSetDriverMode(8, 0);
    kdSetDriverMode(9, 0);
    kdSetHandler(pdgGunHandlerNo, 0);
    pdgGunMode = 0;
}

/* pdGunCheck */
void pdGunCheck(void)
{
    kdGetDriverMode(8);
}

/* pdGunGetPosition */
void pdGunGetPosition(short *x, short *y)
{
    kdGetGunPosition(x, y);
}

/* pdGunSetFlashColor */
void pdGunSetFlashColor(int color)
{
    kdSetDriverMode(9, color);
}

void pdGunGetFlashColor(void)
{
    int driver_mode = kdGetDriverMode(9);
    (void)driver_mode;
}

int pdGunGetLatchedPort(void)
{
    int port = kdGetGunLatchedPort();
    if (port > 0)
        port = pd_gun_latched_ports[port];
    return port;
}
